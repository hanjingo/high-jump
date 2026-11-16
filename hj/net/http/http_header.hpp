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


#ifndef HTTP_HEADER_HPP
#define HTTP_HEADER_HPP

#include <algorithm>
#include <chrono>
#include <cctype>
#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace hj::http
{

enum class tls_version
{
    tls_1_2,
    tls_1_3
};

enum class method
{
    get,
    post,
    put,
    patch,
    del,
    head,
    options
};

enum class error
{
    none = 0,
    connection,
    tls,
    protocol,
    canceled,
    unsupported,
    unknown
};

enum class backoff_strategy
{
    fixed,
    exponential_jitter
};

struct case_insensitive_hash
{
    using is_transparent = void;
    std::size_t operator()(std::string_view key) const noexcept
    {
        std::size_t hash = 0;
        for(char c : key)
            hash = hash * 31
                   + static_cast<std::size_t>(
                       std::tolower(static_cast<unsigned char>(c)));
        return hash;
    }
};

struct case_insensitive_equal
{
    using is_transparent = void;
    bool operator()(std::string_view lhs, std::string_view rhs) const noexcept
    {
        return lhs.size() == rhs.size()
               && std::equal(
                   lhs.begin(),
                   lhs.end(),
                   rhs.begin(),
                   [](char a, char b) {
                       return std::tolower(static_cast<unsigned char>(a))
                              == std::tolower(static_cast<unsigned char>(b));
                   });
    }
};

struct timeout
{
    std::chrono::milliseconds connect{5000};
    std::chrono::milliseconds read{5000};
    std::chrono::milliseconds write{5000};

    timeout(std::chrono::milliseconds t)
        : connect(t)
        , read(t)
        , write(t)
    {
    }
    timeout(std::chrono::milliseconds c,
            std::chrono::milliseconds r,
            std::chrono::milliseconds w)
        : connect(c)
        , read(r)
        , write(w)
    {
    }
    timeout() = default;
};

struct proxy_config
{
    std::string        host;
    int                port{0};
    std::string        username;
    std::string        password;
    [[nodiscard]] bool valid() const noexcept
    {
        return !host.empty() && port > 0 && port <= 65535;
    }
};

struct tls_config
{
    bool        verify_server_certificate{true};
    bool        verify_hostname{true};
    std::string ca_cert_path;
    std::string ca_cert_dir;
    std::string client_cert_path;
    std::string client_key_path;
};

struct ssl_config
{
    std::string cert_path;
    std::string private_key_path;
    std::string passphrase;
    bool        client_auth{false};
    std::string ca_cert_path;
    std::string ca_cert_dir;
    tls_version min_version{tls_version::tls_1_2};
};

struct request_metrics
{
    hj::http::method          method{hj::http::method::get};
    std::string               url;
    int                       status{0};
    std::chrono::microseconds latency{0};
    std::size_t               retry_count{0};
    hj::http::error           error{hj::http::error::none};
    std::string               error_message;
    std::size_t               request_body_bytes{0};
    std::size_t               response_body_bytes{0};
};

struct server_metrics
{
    hj::http::method          method{hj::http::method::get};
    std::string               path;
    int                       status{200};
    std::chrono::microseconds latency{0};
    std::size_t               request_body_bytes{0};
    std::size_t               response_body_bytes{0};
    std::string               client_ip;
};

class headers
{
  public:
    using container_type = std::unordered_multimap<std::string,
                                                   std::string,
                                                   case_insensitive_hash,
                                                   case_insensitive_equal>;

    headers() = default;
    headers(std::initializer_list<std::pair<std::string, std::string>> init)
    {
        for(const auto &[k, v] : init)
            _headers.emplace(k, v);
    }

    void append(std::string key, std::string value)
    {
        _headers.emplace(std::move(key), std::move(value));
    }
    void set(std::string key, std::string value)
    {
        auto range = _headers.equal_range(key);
        _headers.erase(range.first, range.second);
        _headers.emplace(std::move(key), std::move(value));
    }

    [[nodiscard]] std::string get(std::string_view key) const
    {
        auto it = _headers.find(std::string(key));
        return (it != _headers.end()) ? it->second : std::string{};
    }

    [[nodiscard]] std::vector<std::string> get_all(std::string_view key) const
    {
        std::vector<std::string> result;
        auto [begin, end] = _headers.equal_range(std::string(key));
        for(auto it = begin; it != end; ++it)
            result.push_back(it->second);
        return result;
    }

    [[nodiscard]] bool contains(std::string_view key) const
    {
        return _headers.find(std::string(key)) != _headers.end();
    }
    [[nodiscard]] bool empty() const noexcept { return _headers.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return _headers.size(); }

    auto begin() noexcept { return _headers.begin(); }
    auto end() noexcept { return _headers.end(); }
    auto begin() const noexcept { return _headers.begin(); }
    auto end() const noexcept { return _headers.end(); }

  private:
    container_type _headers;
};

struct response
{
    int               status{200};
    std::string       body;
    hj::http::headers headers;

    bool            transport_success{false};
    hj::http::error error{hj::http::error::none};
    std::string     error_message;

    [[nodiscard]] bool ok() const noexcept
    {
        return transport_success && status >= 200 && status < 300;
    }
    [[nodiscard]] explicit operator bool() const noexcept { return ok(); }
};

struct retry_policy
{
    std::size_t               max_retries{0};
    std::chrono::milliseconds initial_delay{100};
    std::chrono::milliseconds max_delay{3000};
    backoff_strategy          backoff{backoff_strategy::exponential_jitter};

    bool retry_only_if_idempotent{true};
    bool respect_retry_after{true};

    std::function<bool(const response &)> should_retry_fn{
        [](const response &res) {
            if(!res.transport_success)
                return res.error == error::connection
                       || res.error == error::protocol;
            return res.status == 429 || res.status == 500 || res.status == 502
                   || res.status == 503 || res.status == 504;
        }};
};

struct request
{
    hj::http::method  method{hj::http::method::get};
    std::string       path{"/"};
    hj::http::headers headers{};
    std::string       body{};
    std::string       content_type{};
    std::string       client_ip{};

    using query_params = std::vector<std::pair<std::string, std::string>>;
    query_params                     query{};
    std::optional<hj::http::timeout> timeout{std::nullopt};
    std::optional<retry_policy>      retry{std::nullopt};
    std::optional<bool>              is_idempotent{std::nullopt};

    [[nodiscard]] bool idempotent() const noexcept
    {
        if(is_idempotent.has_value())
            return is_idempotent.value();
        if(headers.contains("Idempotency-Key")
           || headers.contains("X-Request-ID"))
            return true;
        return method == method::get || method == method::put
               || method == method::del || method == method::head
               || method == method::options;
    }
};

struct stream_options
{
    std::function<bool(std::string_view)> on_data;
};

struct stream_response
{
    int               status{0};
    hj::http::headers headers;
    bool              transport_success{false};
    hj::http::error   error{error::none};
    std::string       error_message;
    std::size_t       body_bytes{0};

    [[nodiscard]] bool ok() const noexcept
    {
        return transport_success && status >= 200 && status < 300;
    }
    [[nodiscard]] explicit operator bool() const noexcept { return ok(); }
};

using logger_callback = std::function<void(const request_metrics &)>;
using handler         = std::function<void(const request &, response &)>;
using exception_handler =
    std::function<void(const request &, response &, std::exception_ptr)>;
using server_metrics_handler = std::function<void(const server_metrics &)>;

namespace detail
{
inline std::string url_encode(std::string_view value)
{
    static constexpr char hex_digits[] = "0123456789ABCDEF";
    std::string           escaped;
    escaped.reserve(value.size() * 3);
    for(char ch : value)
    {
        auto c = static_cast<unsigned char>(ch);
        if((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
           || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_'
           || c == '~')
            escaped += static_cast<char>(c);
        else
        {
            escaped += '%';
            escaped += hex_digits[(c >> 4) & 0x0F];
            escaped += hex_digits[c & 0x0F];
        }
    }
    return escaped;
}

inline std::string build_full_path(std::string_view             path,
                                   const request::query_params &query,
                                   bool sort_query = true)
{
    if(query.empty())
        return std::string(path);
    std::string full_path(path);
    full_path += "?";
    bool first        = true;
    auto append_param = [&](const std::string &k, const std::string &v) {
        if(!first)
            full_path += "&";
        full_path += url_encode(k) + "=" + url_encode(v);
        first = false;
    };

    if(sort_query)
    {
        auto sorted_query = query;
        std::sort(sorted_query.begin(), sorted_query.end());
        for(const auto &[k, v] : sorted_query)
            append_param(k, v);
    } else
    {
        for(const auto &[k, v] : query)
            append_param(k, v);
    }
    return full_path;
}

[[nodiscard]] inline std::string_view to_string(method m) noexcept
{
    switch(m)
    {
        case method::get:
            return "GET";
        case method::post:
            return "POST";
        case method::put:
            return "PUT";
        case method::patch:
            return "PATCH";
        case method::del:
            return "DELETE";
        case method::head:
            return "HEAD";
        case method::options:
            return "OPTIONS";
    }
    return "UNKNOWN";
}
} // namespace detail
} // namespace hj::http

#endif // HTTP_HEADER_HPP