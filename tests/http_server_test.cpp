#include <gtest/gtest.h>
#include <hj/net/http/http_server.hpp>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstring>
#include <chrono>
#include <future>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace
{
int reserve_ephemeral_port()
{
#if defined(_WIN32)
    static const bool winsock_started = [] {
        WSADATA data{};
        return WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }();
    if(!winsock_started)
        throw std::runtime_error("WSAStartup failed");
    SOCKET fd = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if(fd == INVALID_SOCKET)
        throw std::runtime_error("Failed to create port probe socket");
#else
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if(fd < 0)
        throw std::runtime_error("Failed to create port probe socket");
#endif

    sockaddr_in address{};
    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port        = 0;
    if(::bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0)
    {
#if defined(_WIN32)
        closesocket(fd);
#else
        ::close(fd);
#endif
        throw std::runtime_error("Failed to reserve ephemeral port");
    }

#if defined(_WIN32)
    int address_length = sizeof(address);
#else
    socklen_t address_length = sizeof(address);
#endif
    if(::getsockname(fd,
                     reinterpret_cast<sockaddr *>(&address),
                     &address_length)
       != 0)
    {
#if defined(_WIN32)
        closesocket(fd);
#else
        ::close(fd);
#endif
        throw std::runtime_error("Failed to read ephemeral port");
    }
    const int port = ntohs(address.sin_port);
#if defined(_WIN32)
    closesocket(fd);
#else
    ::close(fd);
#endif
    return port;
}

int start_server_on_ephemeral_port(hj::http::server  &server,
                                   const std::string &host = "127.0.0.1")
{
    const int port = reserve_ephemeral_port();
    if(!server.listen_async(host, port).get())
        throw std::runtime_error("Server failed to listen on ephemeral port");
    return port;
}

class test_client
{
  public:
    test_client(std::string host, int port)
        : _host(std::move(host))
        , _port(port)
    {
    }

    using result = std::unique_ptr<hj::http::response>;

    result Get(std::string_view path, const hj::http::headers &headers = {})
    {
        return _request("GET", path, {}, {}, headers);
    }
    result Post(std::string_view path,
                std::string_view body,
                std::string_view content_type = "text/plain")
    {
        return _request("POST", path, body, content_type, {});
    }
    result Post(std::string_view         path,
                const hj::http::headers &headers,
                std::string_view         body,
                std::string_view         content_type = "text/plain")
    {
        return _request("POST", path, body, content_type, headers);
    }
    result Put(std::string_view path,
               std::string_view body,
               std::string_view content_type = "text/plain")
    {
        return _request("PUT", path, body, content_type, {});
    }
    result Patch(std::string_view path,
                 std::string_view body,
                 std::string_view content_type = "text/plain")
    {
        return _request("PATCH", path, body, content_type, {});
    }
    result Delete(std::string_view path)
    {
        return _request("DELETE", path, {}, {}, {});
    }
    result Head(std::string_view path)
    {
        return _request("HEAD", path, {}, {}, {});
    }
    result Options(std::string_view path)
    {
        return _request("OPTIONS", path, {}, {}, {});
    }

    void set_keep_alive(bool) {}
    void set_read_timeout(int, int) {}
    void set_write_timeout(int, int) {}

  private:
#if defined(_WIN32)
    using socket_handle = SOCKET;
    static constexpr socket_handle invalid_socket = INVALID_SOCKET;
#else
    using socket_handle = int;
    static constexpr socket_handle invalid_socket = -1;
#endif

    static void _close_socket(socket_handle socket)
    {
#if defined(_WIN32)
        closesocket(socket);
#else
        ::close(socket);
#endif
    }

    result _request(std::string_view            method,
                    std::string_view            path,
                    std::string_view            body,
                    std::string_view            content_type,
                    const hj::http::headers    &headers)
    {
#if defined(_WIN32)
        static const bool winsock_started = [] {
            WSADATA data{};
            return WSAStartup(MAKEWORD(2, 2), &data) == 0;
        }();
        if(!winsock_started)
            return nullptr;
#endif
        addrinfo hints{};
        hints.ai_family   = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        addrinfo *addresses = nullptr;
        const auto service = std::to_string(_port);
        if(getaddrinfo(_host.c_str(), service.c_str(), &hints, &addresses) != 0)
            return nullptr;

        socket_handle socket = invalid_socket;
        for(auto *address = addresses; address; address = address->ai_next)
        {
            socket = ::socket(address->ai_family,
                              address->ai_socktype,
                              address->ai_protocol);
            if(socket == invalid_socket)
                continue;
            if(::connect(socket, address->ai_addr,
                         static_cast<int>(address->ai_addrlen)) == 0)
                break;
            _close_socket(socket);
            socket = invalid_socket;
        }
        freeaddrinfo(addresses);
        if(socket == invalid_socket)
            return nullptr;

        std::string request;
        request.reserve(method.size() + path.size() + body.size() + 256);
        request.append(method).append(" ").append(path).append(" HTTP/1.1\r\n");
        request.append("Host: ").append(_host).append(":")
            .append(service).append("\r\nConnection: close\r\n");
        if(!content_type.empty() && !headers.contains("Content-Type"))
            request.append("Content-Type: ").append(content_type).append("\r\n");
        for(const auto &[key, value] : headers)
            request.append(key).append(": ").append(value).append("\r\n");
        if(!body.empty() && !headers.contains("Content-Length"))
            request.append("Content-Length: ").append(std::to_string(body.size()))
                .append("\r\n");
        request.append("\r\n").append(body);

        std::size_t sent = 0;
        while(sent < request.size())
        {
#if defined(_WIN32)
            const int count = ::send(socket,
                                     request.data() + sent,
                                     static_cast<int>(std::min<std::size_t>(
                                         request.size() - sent, INT_MAX)),
                                     0);
#else
            const auto count = ::send(socket,
                                      request.data() + sent,
                                      request.size() - sent,
                                      0);
#endif
            if(count <= 0)
            {
                _close_socket(socket);
                return nullptr;
            }
            sent += static_cast<std::size_t>(count);
        }

        std::string raw_response;
        char        buffer[8192];
        for(;;)
        {
#if defined(_WIN32)
            const int count = ::recv(socket, buffer, sizeof(buffer), 0);
#else
            const auto count = ::recv(socket, buffer, sizeof(buffer), 0);
#endif
            if(count <= 0)
                break;
            raw_response.append(buffer, static_cast<std::size_t>(count));
        }
        _close_socket(socket);

        const auto header_end = raw_response.find("\r\n\r\n");
        if(header_end == std::string::npos)
            return nullptr;

        auto response = std::make_unique<hj::http::response>();
        const auto status_end = raw_response.find("\r\n");
        if(status_end == std::string::npos)
            return nullptr;
        std::istringstream status_line(raw_response.substr(0, status_end));
        std::string        http_version;
        status_line >> http_version >> response->status;
        if(!status_line || http_version.rfind("HTTP/", 0) != 0)
            return nullptr;

        std::size_t line_start = status_end + 2;
        while(line_start < header_end)
        {
            const auto line_end = raw_response.find("\r\n", line_start);
            const auto limit = line_end == std::string::npos || line_end > header_end
                                   ? header_end
                                   : line_end;
            const auto colon = raw_response.find(':', line_start);
            if(colon != std::string::npos && colon < limit)
            {
                std::string key = raw_response.substr(line_start, colon - line_start);
                std::size_t value_start = colon + 1;
                while(value_start < limit
                      && (raw_response[value_start] == ' '
                          || raw_response[value_start] == '\t'))
                    ++value_start;
                std::string value = raw_response.substr(value_start, limit - value_start);
                response->headers.append(std::move(key), std::move(value));
            }
            line_start = limit + 2;
        }

        if(method != "HEAD")
            response->body = raw_response.substr(header_end + 4);
        response->transport_success = true;
        return response;
    }

    std::string _host;
    int         _port;
};} // namespace

TEST(http_server, construct)
{
    EXPECT_NO_THROW({ hj::http::server server; });
}

TEST(http_server, route_convenience_methods)
{
    hj::http::server server;

    server
        .get("/get",
             [](const hj::http::request &, hj::http::response &res) {
                 res.status = 200;
             })
        .post("/post",
              [](const hj::http::request &, hj::http::response &res) {
                  res.status = 200;
              })
        .put("/put",
             [](const hj::http::request &, hj::http::response &res) {
                 res.status = 200;
             })
        .patch("/patch",
               [](const hj::http::request &, hj::http::response &res) {
                   res.status = 200;
               })
        .del("/del",
             [](const hj::http::request &, hj::http::response &res) {
                 res.status = 200;
             })
        .head("/head",
              [](const hj::http::request &, hj::http::response &res) {
                  res.status = 200;
              })
        .options("/options",
                 [](const hj::http::request &, hj::http::response &res) {
                     res.status = 200;
                 });

    SUCCEED();
}

TEST(http_server, generic_route_method)
{
    hj::http::server server;

    server.route(hj::http::method::patch,
                 "/patch_generic",
                 [](const hj::http::request &req, hj::http::response &res) {
                     EXPECT_EQ(req.method, hj::http::method::patch);
                     res.status = 200;
                     res.body   = "patched";
                 });

    SUCCEED();
}

TEST(http_server, start_and_stop_integration)
{
    hj::http::server server;
    server.patch("/resource",
                 [](const hj::http::request &req, hj::http::response &res) {
                     EXPECT_EQ(req.method, hj::http::method::patch);
                     res.status = 200;
                     res.body   = "patched_ok";
                 });

    int         port = start_server_on_ephemeral_port(server);
    test_client client("127.0.0.1", port);
    auto        res = client.Patch("/resource", "", "text/plain");

    ASSERT_NE(res, nullptr);
    EXPECT_EQ(res->status, 200);
    EXPECT_EQ(res->body, "patched_ok");

    server.stop();
    EXPECT_FALSE(server.is_running());
}

TEST(http_server, handler_exception_handling)
{
    hj::http::server server;

    server.get("/throw_std",
               [](const hj::http::request &, hj::http::response &) {
                   throw std::runtime_error("db error");
               });

    server.get(
        "/throw_unknown",
        [](const hj::http::request &, hj::http::response &) { throw 42; });

    int         port = start_server_on_ephemeral_port(server);
    test_client client("127.0.0.1", port);

    auto res1 = client.Get("/throw_std");
    ASSERT_NE(res1, nullptr);
    EXPECT_EQ(res1->status, 500);
    EXPECT_EQ(res1->headers.get("Content-Type"), "application/json");
    EXPECT_EQ(res1->body, R"({"error": "Internal Server Error"})");

    auto res2 = client.Get("/throw_unknown");
    ASSERT_NE(res2, nullptr);
    EXPECT_EQ(res2->status, 500);
    EXPECT_EQ(res2->body, R"({"error": "Internal Server Error"})");

    server.stop();
}

TEST(http_server, start_and_stop_async)
{
    hj::http::server server;
    server.get("/ping", [](const hj::http::request &, hj::http::response &res) {
        res.body = "pong";
    });

    int         port = start_server_on_ephemeral_port(server);
    test_client client("127.0.0.1", port);
    auto        res = client.Get("/ping");
    ASSERT_NE(res, nullptr);
    EXPECT_EQ(res->body, "pong");

    server.stop();
}

TEST(http_server, all_http_methods)
{
    hj::http::server server;

    server.get("/test",
               [](const hj::http::request &req, hj::http::response &res) {
                   EXPECT_EQ(req.method, hj::http::method::get);
                   res.body = "GET_OK";
               });

    server.post("/test",
                [](const hj::http::request &req, hj::http::response &res) {
                    EXPECT_EQ(req.method, hj::http::method::post);
                    res.body = "POST_OK";
                });

    server.put("/test",
               [](const hj::http::request &req, hj::http::response &res) {
                   EXPECT_EQ(req.method, hj::http::method::put);
                   res.body = "PUT_OK";
               });

    server.patch("/test",
                 [](const hj::http::request &req, hj::http::response &res) {
                     EXPECT_EQ(req.method, hj::http::method::patch);
                     res.body = "PATCH_OK";
                 });

    server.del("/test",
               [](const hj::http::request &req, hj::http::response &res) {
                   EXPECT_EQ(req.method, hj::http::method::del);
                   res.body = "DELETE_OK";
               });

    server.head("/test",
                [](const hj::http::request &req, hj::http::response &res) {
                    EXPECT_EQ(req.method, hj::http::method::head);
                    res.headers.set("X-Head-Status", "Pass");
                });

    server.options("/test",
                   [](const hj::http::request &req, hj::http::response &res) {
                       EXPECT_EQ(req.method, hj::http::method::options);
                       res.headers.set(
                           "Allow",
                           "GET, POST, PUT, PATCH, DELETE, HEAD, OPTIONS");
                   });

    int         port = start_server_on_ephemeral_port(server);
    test_client client("127.0.0.1", port);

    // 1. GET
    auto res_get = client.Get("/test");
    ASSERT_NE(res_get, nullptr);
    EXPECT_EQ(res_get->status, 200);
    EXPECT_EQ(res_get->body, "GET_OK");

    // 2. POST
    auto res_post = client.Post("/test", "data", "text/plain");
    ASSERT_NE(res_post, nullptr);
    EXPECT_EQ(res_post->status, 200);
    EXPECT_EQ(res_post->body, "POST_OK");

    // 3. PUT
    auto res_put = client.Put("/test", "data", "text/plain");
    ASSERT_NE(res_put, nullptr);
    EXPECT_EQ(res_put->status, 200);
    EXPECT_EQ(res_put->body, "PUT_OK");

    // 4. PATCH
    auto res_patch = client.Patch("/test", "data", "text/plain");
    ASSERT_NE(res_patch, nullptr);
    EXPECT_EQ(res_patch->status, 200);
    EXPECT_EQ(res_patch->body, "PATCH_OK");

    // 5. DELETE
    auto res_del = client.Delete("/test");
    ASSERT_NE(res_del, nullptr);
    EXPECT_EQ(res_del->status, 200);
    EXPECT_EQ(res_del->body, "DELETE_OK");

    // 6. HEAD
    auto res_head = client.Head("/test");
    ASSERT_NE(res_head, nullptr);
    EXPECT_EQ(res_head->status, 200);
    EXPECT_TRUE(res_head->body.empty());
    EXPECT_EQ(res_head->headers.get("X-Head-Status"), "Pass");

    // 7. OPTIONS
    auto res_opt = client.Options("/test");
    ASSERT_NE(res_opt, nullptr);
    EXPECT_EQ(res_opt->status, 200);
    EXPECT_EQ(res_opt->headers.get("Allow"),
              "GET, POST, PUT, PATCH, DELETE, HEAD, OPTIONS");

    server.stop();
}

TEST(http_server, full_request_parsing)
{
    hj::http::server server;

    server.post("/users",
                [](const hj::http::request &req, hj::http::response &res) {
                    EXPECT_EQ(req.path, "/users");
                    EXPECT_EQ(req.method, hj::http::method::post);

                    ASSERT_GE(req.query.size(), 2u);
                    bool found_id   = false;
                    bool found_page = false;
                    for(const auto &[k, v] : req.query)
                    {
                        if(k == "id" && v == "100")
                            found_id = true;
                        if(k == "page" && v == "2")
                            found_page = true;
                    }
                    EXPECT_TRUE(found_id);
                    EXPECT_TRUE(found_page);

                    EXPECT_EQ(req.content_type, "application/json");
                    EXPECT_EQ(req.headers.get("X-Custom-Header"), "TestValue");
                    EXPECT_EQ(req.body, R"({"name":"foo"})");

                    res.status = 201;
                    res.body   = R"({"status":"created"})";
                });

    int               port = start_server_on_ephemeral_port(server);
    test_client       client("127.0.0.1", port);
    hj::http::headers headers = {{"X-Custom-Header", "TestValue"}};

    auto res = client.Post("/users?id=100&page=2",
                           headers,
                           R"({"name":"foo"})",
                           "application/json");

    ASSERT_NE(res, nullptr);
    EXPECT_EQ(res->status, 201);
    EXPECT_EQ(res->body, R"({"status":"created"})");

    server.stop();
}

TEST(http_server, statuss)
{
    hj::http::server server;

    const std::vector<int> statuss =
        {200, 201, 204, 301, 400, 401, 403, 404, 409, 429, 500, 503};

    for(int code : statuss)
    {
        std::string path = "/status/" + std::to_string(code);
        server.get(path,
                   [code](const hj::http::request &, hj::http::response &res) {
                       res.status = code;
                       if(code != 204)
                       {
                           res.body = "status_" + std::to_string(code);
                       }
                   });
    }

    int         port = start_server_on_ephemeral_port(server);
    test_client client("127.0.0.1", port);

    for(int code : statuss)
    {
        std::string path = "/status/" + std::to_string(code);
        auto        res  = client.Get(path);
        ASSERT_NE(res, nullptr);
        EXPECT_EQ(res->status, code);
        if(code != 204)
        {
            EXPECT_EQ(res->body, "status_" + std::to_string(code));
        }
    }

    server.stop();
}

TEST(http_server, advanced_header_tests)
{
    hj::http::server server;

    server.get("/headers",
               [](const hj::http::request &req, hj::http::response &res) {
                   EXPECT_EQ(req.headers.get("x-request-id"), "req-12345");
                   EXPECT_EQ(req.headers.get("X-REQUEST-ID"), "req-12345");

                   auto cookies = req.headers.get_all("Cookie");
                   EXPECT_GE(cookies.size(), 2u);

                   res.headers.set("Content-Type",
                                   "application/json; charset=utf-8");
                   res.headers.set("X-Request-ID", "resp-98765");
                   res.headers.append("Set-Cookie", "session=abc; Path=/");
                   res.headers.append("Set-Cookie", "theme=dark; Path=/");
                   res.body = R"({"ok":true})";
               });

    int               port = start_server_on_ephemeral_port(server);
    test_client       client("127.0.0.1", port);
    hj::http::headers headers = {{"X-Request-ID", "req-12345"},
                                 {"Cookie", "session=abc"},
                                 {"Cookie", "theme=dark"}};

    auto res = client.Get("/headers", headers);
    ASSERT_NE(res, nullptr);

    EXPECT_EQ(res->headers.get("Content-Type"),
              "application/json; charset=utf-8");
    EXPECT_EQ(res->headers.get("X-Request-ID"), "resp-98765");

    const auto set_cookies = res->headers.get_all("Set-Cookie");
    EXPECT_EQ(set_cookies.size(), 2u);

    server.stop();
}

// TEST(http_server, multi_client_high_pressure)
// {
//     hj::http::server server;

//     std::atomic<uint64_t> total_requests{0};
//     std::atomic<uint64_t> total_errors{0};

//     server.get(
//         "/benchmark",
//         [&](const hj::http::request &req, hj::http::response &res) {
//             total_requests.fetch_add(1, std::memory_order_relaxed);
//             std::string client_id = req.headers.get("X-Client-ID");
//             res.status       = 200;
//             res.body              = "echo:" + client_id;
//         });

//     int port = start_server_on_ephemeral_port(server);

//     constexpr int NUM_THREADS         = 10;
//     constexpr int REQUESTS_PER_THREAD = 50;

//     std::vector<std::thread> threads;
//     threads.reserve(NUM_THREADS);

//     for(int t = 0; t < NUM_THREADS; ++t)
//     {
//         threads.emplace_back([t, port, &total_errors, REQUESTS_PER_THREAD]() {
//             test_client client("127.0.0.1", port);
//             client.set_keep_alive(true);

//             std::string      client_id = "thread_" + std::to_string(t);
//             hj::http::headers headers   = {{"X-Client-ID", client_id}};

//             for(int i = 0; i < REQUESTS_PER_THREAD; ++i)
//             {
//                 auto res = client.Get("/benchmark", headers);
//                 if(!res || res->status != 200
//                    || res->body != ("echo:" + client_id))
//                 {
//                     total_errors.fetch_add(1, std::memory_order_relaxed);
//                 }
//             }
//         });
//     }

//     for(auto &th : threads)
//     {
//         if(th.joinable())
//             th.join();
//     }

//     EXPECT_EQ(total_errors.load(), 0u);
//     EXPECT_EQ(total_requests.load(),
//               static_cast<uint64_t>(NUM_THREADS * REQUESTS_PER_THREAD));

//     server.stop();
// }

TEST(http_server, custom_exception_handler)
{
    hj::http::server server;

    struct invalid_param_error : public std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    server.set_exception_handler([](const hj::http::request &req,
                                    hj::http::response      &resp,
                                    std::exception_ptr       ep) {
        try
        {
            if(ep)
                std::rethrow_exception(ep);
        }
        catch(const invalid_param_error &e)
        {
            resp.status = 400;
            resp.headers.set("Content-Type", "application/json");
            resp.body =
                R"({"code": 40001, "msg": ")" + std::string(e.what()) + R"("})";
        }
        catch(const std::exception &e)
        {
            resp.status = 500;
            resp.headers.set("Content-Type", "application/json");
            resp.body = R"({"code": 50000, "msg": "Custom Server Error"})";
        }
    });

    server.get("/bad_param",
               [](const hj::http::request &, hj::http::response &) {
                   throw invalid_param_error("field 'age' is required");
               });

    server.get("/crash", [](const hj::http::request &, hj::http::response &) {
        throw std::runtime_error("db crash");
    });

    int         port = start_server_on_ephemeral_port(server);
    test_client client("127.0.0.1", port);

    auto res1 = client.Get("/bad_param");
    ASSERT_NE(res1, nullptr);
    EXPECT_EQ(res1->status, 400);
    EXPECT_EQ(res1->body,
              R"({"code": 40001, "msg": "field 'age' is required"})");

    auto res2 = client.Get("/crash");
    ASSERT_NE(res2, nullptr);
    EXPECT_EQ(res2->status, 500);
    EXPECT_EQ(res2->body, R"({"code": 50000, "msg": "Custom Server Error"})");

    server.stop();
}

TEST(http_server, basic_metrics_collection)
{
    hj::http::server server;

    std::atomic<bool>        metric_collected{false};
    hj::http::server_metrics recorded_metrics;

    server.set_metrics_handler([&](const hj::http::server_metrics &m) {
        recorded_metrics = m;
        metric_collected.store(true);
    });

    server.post("/data",
                [](const hj::http::request &req, hj::http::response &res) {
                    res.status = 201;
                    res.body   = "created";
                });

    int         port = start_server_on_ephemeral_port(server);
    test_client client("127.0.0.1", port);
    auto        res = client.Post("/data", "hello server", "text/plain");

    ASSERT_NE(res, nullptr);
    EXPECT_EQ(res->status, 201);

    EXPECT_TRUE(metric_collected.load());
    EXPECT_EQ(recorded_metrics.method, hj::http::method::post);
    EXPECT_EQ(recorded_metrics.path, "/data");
    EXPECT_EQ(recorded_metrics.status, 201);
    EXPECT_EQ(recorded_metrics.request_body_bytes,
              std::string("hello server").size());
    EXPECT_EQ(recorded_metrics.response_body_bytes,
              std::string("created").size());
    EXPECT_GE(recorded_metrics.latency, std::chrono::microseconds::zero());

    server.stop();
}

TEST(http_server, move_before_start)
{
    {
        hj::http::server server_a;
        server_a.get("/ping",
                     [](const hj::http::request &, hj::http::response &res) {
                         res.body = "pong_a";
                     });

        hj::http::server server_b(std::move(server_a));

        int         port = start_server_on_ephemeral_port(server_b);
        test_client client("127.0.0.1", port);
        auto        res = client.Get("/ping");

        ASSERT_NE(res, nullptr);
        EXPECT_EQ(res->status, 200);
        EXPECT_EQ(res->body, "pong_a");

        server_b.stop();
    }
}

TEST(http_server, edge_cases)
{
    // 1. stop before listen
    {
        hj::http::server server;
        EXPECT_NO_THROW(server.stop());
        EXPECT_FALSE(server.is_running());
    }

    // 2. stop twice
    {
        hj::http::server server;
        int              port = start_server_on_ephemeral_port(server);
        EXPECT_TRUE(server.is_running());

        server.stop();
        EXPECT_FALSE(server.is_running());
        EXPECT_NO_THROW(server.stop());
    }

    // 3. destructor while running
    {
        auto server = std::make_unique<hj::http::server>();
        int  port   = start_server_on_ephemeral_port(*server);
        EXPECT_TRUE(server->is_running());
        EXPECT_NO_THROW(server.reset());
    }

    // 4. start after stop
    {
        std::atomic<int> call_count{0};
        hj::http::server server;

        server.get("/ping",
                   [&](const hj::http::request &, hj::http::response &res) {
                       res.body = (call_count.load() == 0) ? "pong1" : "pong2";
                   });

        int         port1 = start_server_on_ephemeral_port(server);
        test_client client1("127.0.0.1", port1);
        auto        res1 = client1.Get("/ping");
        ASSERT_NE(res1, nullptr);
        EXPECT_EQ(res1->body, "pong1");

        server.stop();
        EXPECT_FALSE(server.is_running());

        call_count.store(1);
        int         port2 = start_server_on_ephemeral_port(server);
        test_client client2("127.0.0.1", port2);
        auto        res2 = client2.Get("/ping");
        ASSERT_NE(res2, nullptr);
        EXPECT_EQ(res2->body, "pong2");

        server.stop();
    }
}

TEST(http_server, industrial_high_pressure)
{
    hj::http::server server;

    server.get("/small",
               [](const hj::http::request &, hj::http::response &res) {
                   res.status = 200;
                   res.body   = "OK";
               });

    server.post("/large",
                [](const hj::http::request &req, hj::http::response &res) {
                    res.status = 200;
                    res.body   = "echo_size:" + std::to_string(req.body.size());
                });

    int port = start_server_on_ephemeral_port(server);

    constexpr int NUM_THREADS         = 2;
    constexpr int REQUESTS_PER_THREAD = 1000;

    std::atomic<uint64_t> total_success{0};
    std::atomic<uint64_t> total_errors{0};

    const std::string large_payload(500 * 1024, 'X');

    std::vector<std::thread> threads;
    threads.reserve(NUM_THREADS);

    auto start_time = std::chrono::high_resolution_clock::now();

    for(int t = 0; t < NUM_THREADS; ++t)
    {
        threads.emplace_back([t,
                              port,
                              &large_payload,
                              &total_success,
                              &total_errors,
                              REQUESTS_PER_THREAD]() {
            test_client client("127.0.0.1", port);

            bool keep_alive = (t % 2 == 0);
            client.set_keep_alive(keep_alive);
            client.set_read_timeout(10, 0);
            client.set_write_timeout(10, 0);

            for(int i = 0; i < REQUESTS_PER_THREAD; ++i)
            {
                if(i % 5 != 0)
                {
                    auto res = client.Get("/small");
                    if(res && res->status == 200 && res->body == "OK")
                    {
                        total_success.fetch_add(1, std::memory_order_relaxed);
                    } else
                    {
                        total_errors.fetch_add(1, std::memory_order_relaxed);
                    }
                } else
                {
                    auto        res = client.Post("/large",
                                                  large_payload,
                                                  "application/octet-stream");
                    std::string expected_body =
                        "echo_size:" + std::to_string(large_payload.size());
                    if(res && res->status == 200 && res->body == expected_body)
                    {
                        total_success.fetch_add(1, std::memory_order_relaxed);
                    } else
                    {
                        total_errors.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            }
        });
    }

    for(auto &th : threads)
    {
        if(th.joinable())
            th.join();
    }

    auto end_time    = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                           end_time - start_time)
                           .count();

    EXPECT_EQ(total_errors.load(), 0u);
    EXPECT_EQ(total_success.load(),
              static_cast<uint64_t>(NUM_THREADS * REQUESTS_PER_THREAD));

    std::cout << "[ STRESS TEST SUMMARY ]" << std::endl;
    std::cout << " Total Requests : " << total_success.load() << std::endl;
    std::cout << " Total Errors   : " << total_errors.load() << std::endl;
    std::cout << " Time Elapsed   : " << duration_ms << " ms" << std::endl;
    if(duration_ms > 0)
    {
        std::cout << " QPS            : "
                  << (total_success.load() * 1000 / duration_ms) << " req/sec"
                  << std::endl;
    }

    server.stop();
}