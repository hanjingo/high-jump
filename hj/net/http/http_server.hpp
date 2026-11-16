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

#ifndef HTTP_SERVER_HPP
#define HTTP_SERVER_HPP

#include <hj/net/http/http_header.hpp>

#include <uwebsockets/App.h>

#include <atomic>
#include <exception>
#include <future>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

namespace hj::http
{

class server
{
  public:
    server()
        : _exception_handler(_default_exception_handler)
    {
    }

    ~server() { stop(); }

    server(const server &)            = delete;
    server &operator=(const server &) = delete;

    server(server &&other) noexcept
    {
        if(other.is_running())
            stop();
        _routes            = std::move(other._routes);
        _exception_handler = std::move(other._exception_handler);
        _metrics_handler   = std::move(other._metrics_handler);
    }

    server &set_exception_handler(exception_handler h)
    {
        if(is_running())
            throw std::logic_error(
                "Cannot change exception_handler while server is running");
        if(h)
            _exception_handler = std::move(h);
        return *this;
    }

    server &set_metrics_handler(server_metrics_handler h)
    {
        if(h)
            _metrics_handler = std::move(h);
        return *this;
    }

    server &route(method m, std::string_view pattern, handler h)
    {
        if(is_running())
            throw std::logic_error(
                "Cannot mutate routes while server is running");
        if(pattern.empty() || !h)
            return *this;

        _routes.push_back({m, std::string(pattern), std::move(h)});
        return *this;
    }

    server &get(std::string_view p, handler h)
    {
        return route(method::get, p, std::move(h));
    }
    server &post(std::string_view p, handler h)
    {
        return route(method::post, p, std::move(h));
    }
    server &put(std::string_view p, handler h)
    {
        return route(method::put, p, std::move(h));
    }
    server &patch(std::string_view p, handler h)
    {
        return route(method::patch, p, std::move(h));
    }
    server &del(std::string_view p, handler h)
    {
        return route(method::del, p, std::move(h));
    }
    server &head(std::string_view p, handler h)
    {
        return route(method::head, p, std::move(h));
    }
    server &options(std::string_view p, handler h)
    {
        return route(method::options, p, std::move(h));
    }

    bool listen(const std::string &host, int port)
    {
        auto fut = listen_async(host, port);
        return fut.get();
    }

    std::future<bool> listen_async(const std::string &host, int port)
    {
        if(is_running())
            throw std::logic_error("Server is already running");

        auto promise = std::make_shared<std::promise<bool>>();
        auto future  = promise->get_future();

        _running.store(true);
        _worker_thread = std::thread([this, host, port, promise]() {
            uWS::App app;

            // 注册所有路由
            for(const auto &route : _routes)
            {
                auto route_handler = [this, h = route.h, m = route.m](
                                         uWS::HttpResponse<false> *res,
                                         uWS::HttpRequest         *req) {
                    auto req_data    = std::make_shared<request>();
                    req_data->method = m;
                    req_data->path   = std::string(req->getUrl());
                    req_data->client_ip =
                        std::string(res->getRemoteAddressAsText());

                    // 解析 Headers
                    for(auto header : *req)
                    {
                        std::string k(header.first);
                        std::string v(header.second);
                        req_data->headers.append(k, v);
                        if(case_insensitive_equal{}(k, "content-type"))
                            req_data->content_type = v;
                    }

                    // 监听链接异常终止
                    auto aborted = std::make_shared<bool>(false);
                    res->onAborted([aborted]() { *aborted = true; });

                    const auto content_length = req->getHeader("content-length");
                    const auto transfer_encoding =
                        req->getHeader("transfer-encoding");
                    if(content_length.empty() && transfer_encoding.empty())
                    {
                        _invoke_handler(res, *req_data, h);
                        return;
                    }

                    // 读取请求 Body
                    auto body_buffer = std::make_shared<std::string>();
                    res->onData([this, res, req_data, body_buffer, aborted, h](
                                    std::string_view chunk,
                                    bool             is_last) {
                        if(*aborted)
                            return;
                        body_buffer->append(chunk.data(), chunk.size());

                        if(is_last)
                        {
                            req_data->body = std::move(*body_buffer);
                            _invoke_handler(res, *req_data, h);
                        }
                    });
                };

                switch(route.m)
                {
                    case method::get:
                        app.get(route.pattern, route_handler);
                        break;
                    case method::post:
                        app.post(route.pattern, route_handler);
                        break;
                    case method::put:
                        app.put(route.pattern, route_handler);
                        break;
                    case method::patch:
                        app.patch(route.pattern, route_handler);
                        break;
                    case method::del:
                        app.del(route.pattern, route_handler);
                        break;
                    case method::head:
                        app.head(route.pattern, route_handler);
                        break;
                    case method::options:
                        app.options(route.pattern, route_handler);
                        break;
                }
            }

            app.listen(host,
                       port,
                       [this, promise, host, port](auto *listen_socket) {
                           if(listen_socket)
                           {
                               _listen_socket = listen_socket;
                               promise->set_value(true);
                           } else
                           {
                               _running.store(false);
                               promise->set_value(false);
                           }
                       });

            if(_running.load())
            {
                app.run();
            }
        });

        return future;
    }

    void stop()
    {
        if(_running.exchange(false))
        {
            if(_listen_socket)
            {
                us_listen_socket_close(0, _listen_socket);
                _listen_socket = nullptr;
            }
            if(_worker_thread.joinable())
            {
                _worker_thread.join();
            }
        }
    }

    bool is_running() const { return _running.load(); }

  private:
    struct route_info
    {
        method      m;
        std::string pattern;
        handler     h;
    };

    static void _default_exception_handler(const request &,
                                           response &resp,
                                           std::exception_ptr)
    {
        resp.status = 500;
        resp.headers.set("Content-Type", "application/json");
        resp.body = R"({"error": "Internal Server Error"})";
    }

    void _invoke_handler(uWS::HttpResponse<false> *res,
                         const request            &req,
                         const handler            &h)
    {
        auto     start_time = std::chrono::steady_clock::now();
        response resp;
        resp.status = 200;

        try
        {
            h(req, resp);
        }
        catch(...)
        {
            resp.status = 500;
            if(_exception_handler)
            {
                try
                {
                    _exception_handler(req, resp, std::current_exception());
                }
                catch(...)
                {
                    _default_exception_handler(req,
                                               resp,
                                               std::current_exception());
                }
            } else
            {
                _default_exception_handler(req, resp, std::current_exception());
            }
        }

        // 写入 Response Status Header
        std::string status_str = _status_text(resp.status);
        res->writeStatus(status_str);

        // 写入 Response Headers
        for(const auto &[k, v] : resp.headers)
        {
            res->writeHeader(k, v);
        }

        // 发送 Response Body 并结束
        res->end(resp.body);

        auto end_time = std::chrono::steady_clock::now();
        if(_metrics_handler)
        {
            server_metrics metrics;
            metrics.method = req.method;
            metrics.path   = req.path;
            metrics.status = resp.status;
            metrics.latency =
                std::chrono::duration_cast<std::chrono::microseconds>(
                    end_time - start_time);
            metrics.request_body_bytes  = req.body.size();
            metrics.response_body_bytes = resp.body.size();
            metrics.client_ip           = req.client_ip;

            try
            {
                _metrics_handler(metrics);
            }
            catch(...)
            {
            }
        }
    }

    static std::string _status_text(int status)
    {
        switch(status)
        {
            case 200: return "200 OK";
            case 201: return "201 Created";
            case 202: return "202 Accepted";
            case 204: return "204 No Content";
            case 301: return "301 Moved Permanently";
            case 302: return "302 Found";
            case 304: return "304 Not Modified";
            case 400: return "400 Bad Request";
            case 401: return "401 Unauthorized";
            case 403: return "403 Forbidden";
            case 404: return "404 Not Found";
            case 405: return "405 Method Not Allowed";
            case 409: return "409 Conflict";
            case 413: return "413 Payload Too Large";
            case 429: return "429 Too Many Requests";
            case 500: return "500 Internal Server Error";
            case 502: return "502 Bad Gateway";
            case 503: return "503 Service Unavailable";
            case 504: return "504 Gateway Timeout";
            default: return std::to_string(status) + " Unknown";
        }
    }

    std::vector<route_info> _routes;
    std::thread             _worker_thread;
    std::atomic<bool>       _running{false};
    us_listen_socket_t     *_listen_socket{nullptr};
    exception_handler       _exception_handler;
    server_metrics_handler  _metrics_handler;
};

} // namespace hj::http

#endif // HTTP_SERVER_HPP
