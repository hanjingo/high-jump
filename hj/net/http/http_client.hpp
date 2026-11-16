/*
 * This file is part of high-jump(hj).
 *
 * Copyright 2025 hanjingo <hehehunanchina@live.com>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * High-performance HTTP/HTTPS Client implementation based on uWebSockets (uSockets)
 */

#ifndef HTTP_CLIENT_HPP
#define HTTP_CLIENT_HPP

#include <hj/net/http/http_header.hpp>

#include <uwebsockets/App.h>
#include <libusockets.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <future>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace hj::http
{

struct client_options
{
    hj::http::timeout timeout{};
    retry_policy      retry{};
    logger_callback   logger{nullptr};
};

class client
{
  public:
    explicit client(const std::string &base_url, client_options options = {})
        : _base_url(base_url)
        , _options(std::move(options))
    {
        _parse_url(_base_url, _is_ssl, _host, _port);
    }

    explicit client(const std::string &base_url,
                    hj::http::timeout  timeout,
                    retry_policy       retry = {})
        : client(base_url,
                 client_options{
                     hj::http::timeout{timeout}, std::move(retry), nullptr})
    {
    }

    ~client() = default;

    client(const client &)            = delete;
    client &operator=(const client &) = delete;

    client(client &&other) noexcept
    {
        _base_url = std::move(other._base_url);
        _host     = std::move(other._host);
        _port     = other._port;
        _is_ssl   = other._is_ssl;
        _options  = std::move(other._options);
        _tls_cfg  = std::move(other._tls_cfg);

    }

    client &operator=(client &&other) noexcept
    {
        if(this != &other)
        {
            _base_url = std::move(other._base_url);
            _host     = std::move(other._host);
            _port     = other._port;
            _is_ssl   = other._is_ssl;
            _options  = std::move(other._options);
            _tls_cfg  = std::move(other._tls_cfg);

        }
        return *this;
    }

    bool configure_tls(const tls_config &config)
    {
        _tls_cfg = config;
        return true;
    }

    void configure_proxy([[maybe_unused]] const proxy_config &proxy)
    {
        // 可选：设置代理信息
    }

    void set_retry_policy(retry_policy policy)
    {
        _options.retry = std::move(policy);
    }

    void set_logger_callback(logger_callback cb)
    {
        _options.logger = std::move(cb);
    }

    response send(const request &req)
    {
        const auto start_time = std::chrono::steady_clock::now();
        const auto policy     = req.retry.value_or(_options.retry);

        std::string full_path = detail::build_full_path(req.path, req.query);
        std::size_t attempt   = 0;
        response    res;

        while(true)
        {
            attempt++;
            res = _execute(req, full_path);

            if(res.ok() || policy.max_retries == 0
               || attempt > policy.max_retries)
                break;

            if(policy.retry_only_if_idempotent && !req.idempotent())
                break;

            if(policy.should_retry_fn && !policy.should_retry_fn(res))
                break;

            _sleep_backoff(attempt, policy, res);
        }

        const auto end_time = std::chrono::steady_clock::now();
        const auto latency =
            std::chrono::duration_cast<std::chrono::microseconds>(end_time
                                                                  - start_time);
        if(_options.logger)
        {
            request_metrics metrics;
            metrics.method              = req.method;
            metrics.url                 = _base_url + full_path;
            metrics.status              = res.status;
            metrics.latency             = latency;
            metrics.retry_count         = attempt - 1;
            metrics.error               = res.error;
            metrics.error_message       = res.error_message;
            metrics.request_body_bytes  = req.body.size();
            metrics.response_body_bytes = res.body.size();

            try
            {
                _options.logger(metrics);
            }
            catch(...)
            {
            }
        }

        return res;
    }

    stream_response stream(const request &req, const stream_options &options)
    {
        const auto start_time = std::chrono::steady_clock::now();

        auto result = _execute_stream(req, options);

        if(_options.logger)
        {
            request_metrics metrics;
            metrics.method = req.method;
            metrics.url =
                _base_url + detail::build_full_path(req.path, req.query);
            metrics.status = result.status;
            metrics.latency =
                std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - start_time);
            metrics.retry_count         = 0;
            metrics.error               = result.error;
            metrics.error_message       = result.error_message;
            metrics.request_body_bytes  = req.body.size();
            metrics.response_body_bytes = result.body_bytes;

            try
            {
                _options.logger(metrics);
            }
            catch(...)
            {
            }
        }

        return result;
    }

    // 快捷请求封装
    response get(std::string_view path, const headers &hdrs = {})
    {
        request req;
        req.method  = method::get;
        req.path    = std::string(path);
        req.headers = hdrs;
        return send(req);
    }

    response post(std::string_view path,
                  std::string_view body,
                  std::string_view content_type = "text/plain",
                  const headers   &hdrs         = {})
    {
        request req;
        req.method       = method::post;
        req.path         = std::string(path);
        req.headers      = hdrs;
        req.body         = std::string(body);
        req.content_type = std::string(content_type);
        return send(req);
    }

    response put(std::string_view path,
                 std::string_view body,
                 std::string_view content_type = {},
                 const headers   &hdrs         = {})
    {
        request req;
        req.method       = method::put;
        req.path         = std::string(path);
        req.headers      = hdrs;
        req.body         = std::string(body);
        req.content_type = std::string(content_type);
        return send(req);
    }

    response patch(std::string_view path,
                   std::string_view body,
                   std::string_view content_type = {},
                   const headers   &hdrs         = {})
    {
        request req;
        req.method       = method::patch;
        req.path         = std::string(path);
        req.headers      = hdrs;
        req.body         = std::string(body);
        req.content_type = std::string(content_type);
        return send(req);
    }

    response del(std::string_view path, const headers &hdrs = {})
    {
        request req;
        req.method  = method::del;
        req.path    = std::string(path);
        req.headers = hdrs;
        return send(req);
    }

    response head(std::string_view path, const headers &hdrs = {})
    {
        request req;
        req.method  = method::head;
        req.path    = std::string(path);
        req.headers = hdrs;
        return send(req);
    }

    response options(std::string_view path, const headers &hdrs = {})
    {
        request req;
        req.method  = method::options;
        req.path    = std::string(path);
        req.headers = hdrs;
        return send(req);
    }

  private:
    void _parse_url(const std::string &url,
                    bool              &is_ssl,
                    std::string       &host,
                    int               &port)
    {
        is_ssl            = (url.rfind("https://", 0) == 0);
        std::size_t start = is_ssl ? 8 : (url.rfind("http://", 0) == 0 ? 7 : 0);
        std::size_t end   = url.find('/', start);
        std::string host_port = (end == std::string::npos)
                                    ? url.substr(start)
                                    : url.substr(start, end - start);

        std::size_t colon = host_port.find(':');
        if(colon != std::string::npos)
        {
            host = host_port.substr(0, colon);
            port = std::stoi(host_port.substr(colon + 1));
        } else
        {
            host = host_port;
            port = is_ssl ? 443 : 80;
        }
    }

    void _start_event_loop()
    {
        _loop_running.store(true);
        _loop_promise = std::make_shared<std::promise<uWS::Loop *>>();
        auto fut      = _loop_promise->get_future();

        _loop_thread = std::thread([this]() {
            auto *loop = uWS::Loop::get();
            loop->addPreHandler(this, [this](uWS::Loop *) {
                std::queue<std::function<void()>> pending;
                {
                    std::lock_guard<std::mutex> lock(_task_mutex);
                    pending.swap(_tasks);
                }
                while(!pending.empty())
                {
                    auto task = std::move(pending.front());
                    pending.pop();
                    task();
                }
            });
            _loop_promise->set_value(loop);

            while(_loop_running.load())
            {
                loop->run();
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        });

        _loop = fut.get();
    }

    void _stop_event_loop()
    {
        if(_loop_running.exchange(false))
        {
            if(_loop_thread.joinable())
            {
                _loop_thread.join();
            }
        }
    }

    response _execute(const request &req, const std::string &full_path)
    {
        response res;
        bool     completed = false;
        _loop = uWS::Loop::get();
        _dispatch_request(
            req,
            full_path,
            req.timeout.value_or(_options.timeout).read,
            [&](response value) {
                res       = std::move(value);
                completed = true;
            },
            nullptr);
        const auto timeout = req.timeout.value_or(_options.timeout).read;
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        while(!completed && std::chrono::steady_clock::now() < deadline)
        {
            _loop->run();
            if(!completed)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if(!completed)
        {
            res.error         = error::connection;
            res.error_message = "Request timed out";
        }
        return res;
    }

    stream_response _execute_stream(const request        &req,
                                    const stream_options &options)
    {
        stream_response sres;
        if(!options.on_data)
        {
            sres.error         = error::unknown;
            sres.error_message = "stream on_data callback is empty";
            return sres;
        }

        std::string full_path = detail::build_full_path(req.path, req.query);
        bool completed = false;
        _loop = uWS::Loop::get();
        _dispatch_request(
            req,
            full_path,
            req.timeout.value_or(_options.timeout).read,
            [&](response r) {
                sres.status            = r.status;
                sres.headers           = std::move(r.headers);
                sres.transport_success = r.transport_success;
                sres.error             = r.error;
                sres.error_message     = r.error_message;
                sres.body_bytes        = r.body.size();
                completed              = true;
            },
            options.on_data);
        const auto timeout = req.timeout.value_or(_options.timeout).read;
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        while(!completed && std::chrono::steady_clock::now() < deadline)
        {
            _loop->run();
            if(!completed)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if(!completed)
        {
            sres.error         = error::connection;
            sres.error_message = "Stream timed out";
        }
        return sres;
    }

    using response_callback = std::function<void(response)>;

    void _enqueue(std::function<void()> task)
    {
        {
            std::lock_guard<std::mutex> lock(_task_mutex);
            _tasks.push(std::move(task));
        }
        if(_loop)
            us_wakeup_loop(reinterpret_cast<us_loop_t *>(_loop));
    }

    struct http_client_context
    {
        std::string                           raw_payload;
        response_callback                     cb;
        std::function<bool(std::string_view)> on_stream_data;
        response                              res;
        std::string                           raw_response_buf;
        bool                                  headers_parsed{false};
    };

    template <int SSL>
    static http_client_context *_get_socket_context_data(
        struct us_socket_t *socket)
    {
        auto *socket_ctx = us_socket_context(SSL, socket);
        auto **ctx = static_cast<http_client_context **>(
            us_socket_context_ext(SSL, socket_ctx));
        return *ctx;
    }

    template <int SSL>
    static struct us_socket_t *_on_socket_open(struct us_socket_t *socket,
                                                int,
                                                char *,
                                                int)
    {
        auto *ctx = _get_socket_context_data<SSL>(socket);
        us_socket_write(
            SSL,
            socket,
            ctx->raw_payload.data(),
            static_cast<int>(ctx->raw_payload.size()),
            0);
        return socket;
    }

    template <int SSL>
    static struct us_socket_t *_on_socket_data(struct us_socket_t *socket,
                                                char *data,
                                                int length)
    {
        auto *ctx = _get_socket_context_data<SSL>(socket);

        if(ctx->on_stream_data)
        {
            if(!ctx->headers_parsed)
            {
                ctx->raw_response_buf.append(data, length);
                const auto pos = ctx->raw_response_buf.find("\r\n\r\n");
                if(pos != std::string::npos)
                {
                    ctx->headers_parsed = true;
                    _parse_http_headers(
                        ctx->raw_response_buf.substr(0, pos), ctx->res);

                    std::string_view chunk(ctx->raw_response_buf.data() + pos + 4,
                                           ctx->raw_response_buf.size() - pos - 4);
                    if(!chunk.empty())
                    {
                        ctx->res.body.append(chunk);
                        if(!ctx->on_stream_data(chunk))
                            us_socket_close(SSL, socket, 0, nullptr);
                    }
                    ctx->raw_response_buf.clear();
                }
            }
            else
            {
                std::string_view chunk(data, static_cast<std::size_t>(length));
                ctx->res.body.append(chunk);
                if(!ctx->on_stream_data(chunk))
                    us_socket_close(SSL, socket, 0, nullptr);
            }
        }
        else
        {
            ctx->raw_response_buf.append(data, length);
        }
        return socket;
    }

    template <int SSL>
    static struct us_socket_t *_on_socket_close(struct us_socket_t *socket,
                                                 int code,
                                                 void *)
    {
        (void) code;
        auto *ctx = _get_socket_context_data<SSL>(socket);

        if(!ctx->on_stream_data)
        {
            const auto pos = ctx->raw_response_buf.find("\r\n\r\n");
            if(pos != std::string::npos)
            {
                _parse_http_headers(ctx->raw_response_buf.substr(0, pos),
                                    ctx->res);
                ctx->res.body = ctx->raw_response_buf.substr(pos + 4);
                ctx->res.transport_success = true;
            }
            else
            {
                ctx->res.transport_success = false;
                ctx->res.error             = error::protocol;
                ctx->res.error_message = "Invalid HTTP response format";
            }
        }
        else
        {
            ctx->res.transport_success = true;
        }

        auto *socket_ctx = us_socket_context(SSL, socket);
        ctx->cb(std::move(ctx->res));
        delete ctx;
        us_socket_context_free(SSL, socket_ctx);
        return socket;
    }

    template <int SSL>
    static struct us_socket_t *_on_socket_connect_error(
        struct us_socket_t *socket, int code)
    {
        auto *ctx = _get_socket_context_data<SSL>(socket);
        ctx->res.transport_success = false;
        ctx->res.error             = error::connection;
        ctx->res.error_message =
            "uSockets connection failed (code " + std::to_string(code) + ")";
        auto *socket_ctx = us_socket_context(SSL, socket);
        ctx->cb(std::move(ctx->res));
        delete ctx;
        us_socket_context_free(SSL, socket_ctx);
        return socket;
    }

    template <int SSL>
    void _register_socket_callbacks(us_socket_context_t *socket_ctx)
    {
        us_socket_context_on_open(SSL, socket_ctx, &_on_socket_open<SSL>);
        us_socket_context_on_data(SSL, socket_ctx, &_on_socket_data<SSL>);
        us_socket_context_on_close(SSL, socket_ctx, &_on_socket_close<SSL>);
        us_socket_context_on_connect_error(
            SSL, socket_ctx, &_on_socket_connect_error<SSL>);
    }

    void _dispatch_request(const request                        &req,
                           const std::string                    &full_path,
                           std::chrono::milliseconds             timeout_ms,
                           response_callback                     cb,
                           std::function<bool(std::string_view)> on_stream_data)
    {
        // 构造 Raw HTTP Request Payload
        std::string raw_req;
        raw_req += std::string(detail::to_string(req.method)) + " " + full_path
                   + " HTTP/1.1\r\n";
        raw_req += "Host: " + _host + ":" + std::to_string(_port) + "\r\n";

        if(!req.content_type.empty())
        {
            raw_req += "Content-Type: " + req.content_type + "\r\n";
        } else if(!req.body.empty())
        {
            raw_req += "Content-Type: text/plain\r\n";
        }

        for(const auto &[k, v] : req.headers)
        {
            raw_req += k + ": " + v + "\r\n";
        }

        if(!req.body.empty())
        {
            raw_req +=
                "Content-Length: " + std::to_string(req.body.size()) + "\r\n";
        } else if(!req.headers.contains("Content-Length"))
        {
            raw_req += "Content-Length: 0\r\n";
        }

        raw_req += "Connection: close\r\n\r\n";
        raw_req += req.body;

        auto *ctx = new http_client_context{std::move(raw_req),
                                            std::move(cb),
                                            std::move(on_stream_data),
                                            {},
                                            {},
                                            false};

        us_socket_context_options_t socket_options{};
        auto *socket_ctx = us_create_socket_context(
            _is_ssl,
            reinterpret_cast<us_loop_t *>(_loop),
            sizeof(http_client_context *),
            socket_options);
        if(!socket_ctx)
        {
            ctx->res.error = error::connection;
            ctx->res.error_message = "Failed to create uSockets context";
            ctx->cb(std::move(ctx->res));
            delete ctx;
            return;
        }

        if(_is_ssl)
            _register_socket_callbacks<1>(socket_ctx);
        else
            _register_socket_callbacks<0>(socket_ctx);

        *static_cast<http_client_context **>(
            us_socket_context_ext(_is_ssl, socket_ctx)) = ctx;

        auto *socket = us_socket_context_connect(_is_ssl,
                                                socket_ctx,
                                                _host.c_str(),
                                                _port,
                                                nullptr,
                                                0,
                                                0);
        if(!socket)
        {
            ctx->res.error = error::connection;
            ctx->res.error_message = "Failed to create uSockets connection";
            ctx->cb(std::move(ctx->res));
            delete ctx;
            us_socket_context_free(_is_ssl, socket_ctx);
            return;
        }
    }

    static void _parse_http_headers(const std::string &header_str,
                                    response          &res)
    {
        std::istringstream stream(header_str);
        std::string        line;
        if(std::getline(stream, line))
        {
            std::istringstream line_stream(line);
            std::string        http_ver;
            line_stream >> http_ver >> res.status;
        }

        while(std::getline(stream, line) && line != "\r")
        {
            auto colon = line.find(':');
            if(colon != std::string::npos)
            {
                std::string k = line.substr(0, colon);
                std::string v = line.substr(colon + 1);
                // trim
                v.erase(0, v.find_first_not_of(" \t"));
                if(!v.empty() && v.back() == '\r')
                    v.pop_back();
                res.headers.append(k, v);
            }
        }
    }

    static void _sleep_backoff(std::size_t         attempt,
                               const retry_policy &policy,
                               const response     &res)
    {
        if(policy.backoff == backoff_strategy::fixed)
        {
            std::this_thread::sleep_for(policy.initial_delay);
            return;
        }

        double temp = policy.initial_delay.count() * std::pow(2.0, attempt - 1);
        auto   max_calculated =
            std::min(static_cast<double>(policy.max_delay.count()), temp);

        thread_local std::random_device  rd;
        thread_local std::mt19937        gen(rd());
        std::uniform_real_distribution<> dis(0.0, max_calculated);

        auto sleep_ms = static_cast<uint64_t>(dis(gen));
        std::this_thread::sleep_for(std::chrono::milliseconds(sleep_ms));
    }

    std::string    _base_url;
    std::string    _host;
    int            _port{80};
    bool           _is_ssl{false};
    client_options _options;
    tls_config     _tls_cfg;

    uWS::Loop                                 *_loop{nullptr};
    std::thread                                _loop_thread;
    std::atomic<bool>                          _loop_running{false};
    std::shared_ptr<std::promise<uWS::Loop *>> _loop_promise;
    std::mutex                                _task_mutex;
    std::queue<std::function<void()>>         _tasks;
};

} // namespace hj::http

#endif // HTTP_CLIENT_HPP
