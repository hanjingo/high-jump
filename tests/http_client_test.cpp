#include <gtest/gtest.h>
#include <hj/net/http/http_client.hpp>
#include <hj/net/http/http_server.hpp>

#include <atomic>
#include <algorithm>
#include <chrono>
#include <future>
#include <thread>
#include <stdexcept>

#if defined(_WIN32)
#include <winsock2.h>
#else
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace hj::test
{

class http_client_test : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        _port = reserve_test_port();
        _base_url = "http://127.0.0.1:" + std::to_string(_port);
    }

    void TearDown() override
    {
        if(_server.is_running())
            _server.stop();
    }

    void start_mock_server()
    {
        if(_server.is_running())
            return;
        auto started = _server.listen_async("127.0.0.1", _port);
        ASSERT_TRUE(started.get());
    }

    static int reserve_test_port()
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
            throw std::runtime_error("socket failed");
#else
        int fd = ::socket(AF_INET, SOCK_STREAM, 0);
        if(fd < 0)
            throw std::runtime_error("socket failed");
#endif
        sockaddr_in address{};
        address.sin_family      = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port        = 0;
        if(::bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address))
           != 0)
        {
#if defined(_WIN32)
            closesocket(fd);
#else
            ::close(fd);
#endif
            throw std::runtime_error("bind failed");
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
            throw std::runtime_error("getsockname failed");
        }
        const int port = ntohs(address.sin_port);
#if defined(_WIN32)
        closesocket(fd);
#else
        ::close(fd);
#endif
        return port;
    }

    hj::http::server _server;
    int              _port{0};
    std::string      _base_url;
};

TEST_F(http_client_test, http_statuss_and_ok_semantics)
{
    _server.get("/status/200",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 200;
                });
    _server.get("/status/201",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 201;
                });
    _server.get("/status/204",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 204;
                });
    _server.get("/status/301",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 301;
                });
    _server.get("/status/302",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 302;
                });
    _server.get("/status/400",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 400;
                });
    _server.get("/status/401",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 401;
                });
    _server.get("/status/403",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 403;
                });
    _server.get("/status/404",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 404;
                });
    _server.get("/status/500",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 500;
                });
    _server.get("/status/502",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 502;
                });
    _server.get("/status/503",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 503;
                });

    start_mock_server();
    hj::http::client client(_base_url);

    for(int code : {200, 201, 204})
    {
        auto res = client.get("/status/" + std::to_string(code));
        EXPECT_TRUE(res.transport_success) << res.error_message;
        EXPECT_EQ(res.status, code);
        EXPECT_TRUE(res.ok());
        EXPECT_TRUE(static_cast<bool>(res));
    }

    for(int code : {301, 302, 400, 401, 403, 404, 500, 502, 503})
    {
        auto res = client.get("/status/" + std::to_string(code));
        EXPECT_TRUE(res.transport_success);
        EXPECT_EQ(res.status, code);
        EXPECT_FALSE(res.ok());
        EXPECT_FALSE(static_cast<bool>(res));
    }
}

TEST_F(http_client_test, response_headers_parsing)
{
    _server.get("/custom-headers",
                [](const hj::http::request &, hj::http::response &res) {
                    res.headers.set("X-Test", "hello");
                    res.headers.set("X-Server-Time", "2026-09-01");
                });

    start_mock_server();
    hj::http::client client(_base_url);
    auto             res = client.get("/custom-headers");

    ASSERT_TRUE(res.ok());
    EXPECT_EQ(res.headers.get("X-Test"), "hello");
    EXPECT_EQ(res.headers.get("x-test"), "hello");
    EXPECT_EQ(res.headers.get("X-Server-Time"), "2026-09-01");
}

TEST_F(http_client_test, request_headers_transmission)
{
    std::string received_auth;
    _server.get("/ping",
                [&](const hj::http::request &req, hj::http::response &res) {
                    if(req.headers.contains("Authorization"))
                    {
                        received_auth = req.headers.get("Authorization");
                        res.status    = 200;
                    } else
                    {
                        res.status = 401;
                    }
                });

    start_mock_server();
    hj::http::client client(_base_url);
    auto res = client.get("/ping", {{"Authorization", "Bearer token-abc-123"}});

    EXPECT_TRUE(res.ok());
    EXPECT_EQ(received_auth, "Bearer token-abc-123");
}

TEST_F(http_client_test, post_content_type_header_validation)
{
    std::string received_content_type;
    std::string received_body;

    _server.post("/api/data",
                 [&](const hj::http::request &req, hj::http::response &res) {
                     received_content_type =
                         req.headers.get("Content-Type");
                     received_body = req.body;
                     res.status    = 200;
                 });

    start_mock_server();
    hj::http::client client(_base_url);
    auto             res =
        client.post("/api/data", R"({"key":"value"})", "application/json");

    EXPECT_TRUE(res.ok());
    EXPECT_EQ(received_content_type, "application/json");
    EXPECT_EQ(received_body, R"({"key":"value"})");
}

TEST_F(http_client_test, empty_response_body_handling)
{
    _server.del("/resource/1",
                   [](const hj::http::request &, hj::http::response &res) {
                       res.status = 204; // No Content
                   });

    start_mock_server();
    hj::http::client client(_base_url);
    auto             res = client.del("/resource/1");

    EXPECT_TRUE(res.ok());
    EXPECT_EQ(res.status, 204);
    EXPECT_TRUE(res.body.empty());
}

TEST_F(http_client_test, read_timeout_behavior)
{
    _server.get("/slow-response",
                [](const hj::http::request &, hj::http::response &res) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(500));
                    res.status = 200;
                });

    hj::http::timeout timeout{std::chrono::milliseconds(100)};
    start_mock_server();
    hj::http::client client(_base_url, timeout);

    auto res = client.get("/slow-response");

    EXPECT_FALSE(res.transport_success);
    EXPECT_FALSE(res.ok());
    EXPECT_EQ(res.error, hj::http::error::protocol);
}

TEST_F(http_client_test, dns_failure_handling)
{
    hj::http::client client("http://domain.invalid.nonexistent.test");

    auto res = client.get("/");

    EXPECT_FALSE(res.transport_success);
    EXPECT_FALSE(res.ok());
    EXPECT_EQ(res.error, hj::http::error::connection);
}

TEST_F(http_client_test, move_semantics_verification)
{
    _server.get("/move-test",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 200;
                    res.body   = "moved_ok";
                });

    start_mock_server();
    hj::http::client client1(_base_url);

    hj::http::client client2(std::move(client1));

    auto res2 = client2.get("/move-test");
    EXPECT_TRUE(res2.ok());
    EXPECT_EQ(res2.body, "moved_ok");

    hj::http::client client3(_base_url);
    client3 = std::move(client2);

    auto res3 = client3.get("/move-test");
    EXPECT_TRUE(res3.ok());
    EXPECT_EQ(res3.body, "moved_ok");
}

#ifdef HJ_ENABLE_HTTPS
TEST(http_client_ssl_test, https_public_endpoint_connection)
{
    hj::http::client client("https://badssl.com");

    tls_config tls;
    tls.verify_server_certificate = true;
    tls.verify_hostname           = true;
    client.configure_tls(tls);

    auto res = client.get("/");
    EXPECT_TRUE(res.transport_success);
    EXPECT_TRUE(res.ok());
}
#endif

TEST_F(http_client_test, metrics_logger_callback_test)
{
    _server.get("/ping", [](const hj::http::request &, hj::http::response &res) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        res.status = 200;
        res.body   = "pong";
    });

    bool                      callback_called = false;
    hj::http::request_metrics captured_metrics;

    hj::http::client_options options;
    options.logger = [&](const hj::http::request_metrics &m) {
        callback_called  = true;
        captured_metrics = m;
    };

    start_mock_server();
    hj::http::client client(_base_url, std::move(options));

    auto res = client.get("/ping");

    EXPECT_TRUE(res.ok());
    EXPECT_TRUE(callback_called);
    EXPECT_EQ(captured_metrics.method, hj::http::method::get);
    EXPECT_EQ(captured_metrics.status, 200);
    EXPECT_EQ(captured_metrics.retry_count, 0);
    EXPECT_GE(captured_metrics.latency.count(), 20000);
}

TEST_F(http_client_test, retry_success_after_failures)
{
    std::atomic<int> attempt_count{0};
    _server.get("/retry-success",
                [&](const hj::http::request &, hj::http::response &res) {
                    int current = ++attempt_count;
                    if(current < 3)
                    {
                        res.status = 500;
                    } else
                    {
                        res.status = 200;
                        res.body   = "success_on_third";
                    }
                });

    hj::http::retry_policy policy;
    policy.max_retries   = 2;
    policy.initial_delay = std::chrono::milliseconds(10);

    hj::http::client_options options;
    options.retry = policy;

    start_mock_server();
    hj::http::client client(_base_url, std::move(options));
    auto             res = client.get("/retry-success");

    EXPECT_TRUE(res.ok());
    EXPECT_EQ(res.status, 200);
    EXPECT_EQ(res.body, "success_on_third");
    EXPECT_EQ(attempt_count.load(), 3);
}

TEST_F(http_client_test, retry_exhausted_failure)
{
    std::atomic<int> attempt_count{0};
    _server.get("/retry-fail",
                [&](const hj::http::request &, hj::http::response &res) {
                    ++attempt_count;
                    res.status = 500;
                });

    hj::http::retry_policy policy;
    policy.max_retries   = 2;
    policy.initial_delay = std::chrono::milliseconds(10);

    hj::http::client_options options;
    options.retry = policy;

    std::size_t captured_retry_count = 0;
    options.logger                   = [&](const hj::http::request_metrics &m) {
        captured_retry_count = m.retry_count;
    };

    start_mock_server();
    hj::http::client client(_base_url, std::move(options));

    auto res = client.get("/retry-fail");

    EXPECT_FALSE(res.ok());
    EXPECT_EQ(res.status, 500);
    EXPECT_EQ(attempt_count.load(), 3);
}

TEST_F(http_client_test, post_default_non_idempotent_no_retry)
{
    std::atomic<int> attempt_count{0};
    _server.post("/post-retry",
                 [&](const hj::http::request &, hj::http::response &res) {
                     ++attempt_count;
                     res.status = 500;
                 });

    hj::http::retry_policy policy;
    policy.max_retries              = 2;
    policy.initial_delay            = std::chrono::milliseconds(10);
    policy.retry_only_if_idempotent = true;

    hj::http::client_options options;
    options.retry = policy;

    start_mock_server();
    hj::http::client client(_base_url, std::move(options));
    auto             res = client.post("/post-retry", "data");

    EXPECT_FALSE(res.ok());
    EXPECT_EQ(attempt_count.load(), 1);
}

TEST_F(http_client_test, post_forced_idempotent_allows_retry)
{
    std::atomic<int> attempt_count{0};
    _server.post("/post-idempotent-retry",
                 [&](const hj::http::request &, hj::http::response &res) {
                     int current = ++attempt_count;
                     if(current < 3)
                     {
                         res.status = 500;
                     } else
                     {
                         res.status = 200;
                     }
                 });

    hj::http::retry_policy policy;
    policy.max_retries   = 2;
    policy.initial_delay = std::chrono::milliseconds(10);

    hj::http::client_options options;
    options.retry = policy;

    start_mock_server();
    hj::http::client client(_base_url, std::move(options));

    hj::http::request req;
    req.method        = hj::http::method::post;
    req.path          = "/post-idempotent-retry";
    req.body          = "data";
    req.is_idempotent = true;

    auto res = client.send(req);

    EXPECT_TRUE(res.ok());
    EXPECT_EQ(attempt_count.load(), 3);
}

TEST_F(http_client_test, tls_error_no_retry)
{
    hj::http::timeout fast_timeout{std::chrono::milliseconds(50)};

    hj::http::retry_policy policy;
    policy.max_retries   = 2;
    policy.initial_delay = std::chrono::milliseconds(10);

    hj::http::client_options options;
    options.timeout = fast_timeout;
    options.retry   = policy;

    hj::http::client client("http://127.0.0.1:1", std::move(options));

    auto start_time = std::chrono::steady_clock::now();
    auto res        = client.get("/");
    auto duration   = std::chrono::duration_cast<std::chrono::milliseconds>(
                          std::chrono::steady_clock::now() - start_time)
                          .count();

    EXPECT_FALSE(res.transport_success);
    EXPECT_EQ(res.error, hj::http::error::connection);

    EXPECT_LT(duration, 500);
}

TEST_F(http_client_test, retry_after_header_respecting)
{
    std::atomic<int> attempt_count{0};
    auto             start_time = std::chrono::steady_clock::now();

    _server.get("/retry-after",
                [&](const hj::http::request &, hj::http::response &res) {
                    int current = ++attempt_count;
                    if(current == 1)
                    {
                        res.status = 429;
                        res.headers.set("Retry-After", "1");
                    } else
                    {
                        res.status = 200;
                    }
                });

    hj::http::retry_policy policy;
    policy.max_retries         = 1;
    policy.respect_retry_after = true;

    hj::http::client_options options;
    options.retry = policy;

    start_mock_server();
    hj::http::client client(_base_url, std::move(options));
    auto             res = client.get("/retry-after");

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                        end_time - start_time)
                        .count();

    EXPECT_TRUE(res.ok());
    EXPECT_EQ(attempt_count.load(), 2);
    EXPECT_GE(duration, 900);
}

TEST_F(http_client_test, concurrent_requests_timeout_isolation)
{
    std::atomic<bool> slow_handler_done{false};

    _server.get("/sleep-100ms",
                [&](const hj::http::request &, hj::http::response &res) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    res.status = 200;
                    res.body   = "fast";
                });

    _server.get("/sleep-1000ms",
                [&](const hj::http::request &, hj::http::response &res) {
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(1000));
                    res.status        = 200;
                    res.body          = "slow";
                    slow_handler_done = true;
                });

    start_mock_server();
    auto future_a = std::async(std::launch::async, [&]() {
        hj::http::client client_a(
            _base_url,
            hj::http::timeout{std::chrono::milliseconds(3000)});
        hj::http::request req;
        req.method  = hj::http::method::get;
        req.path    = "/sleep-1000ms";
        req.timeout = hj::http::timeout{std::chrono::milliseconds(100)};
        return client_a.send(req);
    });

    auto future_b = std::async(std::launch::async, [&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        hj::http::client client_b(
            _base_url,
            hj::http::timeout{std::chrono::milliseconds(3000)});
        hj::http::request req;
        req.method = hj::http::method::get;
        req.path   = "/sleep-100ms";
        return client_b.send(req);
    });

    auto res_a = future_a.get();
    auto res_b = future_b.get();

    EXPECT_FALSE(res_a.transport_success);

    EXPECT_TRUE(res_b.transport_success);
    EXPECT_EQ(res_b.status, 200);
    EXPECT_EQ(res_b.body, "fast");

    while(!slow_handler_done)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

TEST(http_client_test_util, query_parameters_encoding_and_sorting)
{
    hj::http::request::query_params query{{"name", "Harry Potter"},
                                 {"q", "a+b"},
                                 {"url", "https://example.com?a=1&b=2"}};

    std::string result_path =
        hj::http::detail::build_full_path("/search", query);

    EXPECT_EQ(result_path,
              "/search?name=Harry%20Potter"
              "&q=a%2Bb"
              "&url=https%3A%2F%2Fexample.com%3Fa%3D1%26b%3D2");
}

TEST_F(http_client_test, query_parameters_transmission_and_parsing)
{
    std::atomic<bool> query_request_received{false};

    _server.get("/echo-query",
                [&](const hj::http::request &, hj::http::response &res) {
                    query_request_received.store(true);
                    res.status = 200;
                    res.body   = "ok";
                });

    start_mock_server();
    hj::http::client client(_base_url);

    hj::http::request req;
    req.method = hj::http::method::get;
    req.path   = "/echo-query";
    req.query  = {{"name", "Harry Potter"},
                  {"q", "a+b"},
                  {"url", "https://example.com?a=1&b=2"}};

    auto res = client.send(req);

    EXPECT_TRUE(res.ok());
    EXPECT_TRUE(query_request_received.load());
}

TEST_F(http_client_test, stream_get_basic)
{
    constexpr std::string_view body = "hello streaming world";

    _server.get("/stream",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 200;
                    res.headers.set("Content-Type", "text/plain");
                    res.body = "hello streaming world";
                });

    start_mock_server();
    hj::http::client client(_base_url);

    std::string received;

    hj::http::stream_options options;
    options.on_data = [&](std::string_view data) {
        received.append(data.data(), data.size());
        return true;
    };

    hj::http::request req;
    req.method = hj::http::method::get;
    req.path   = "/stream";

    auto res = client.stream(req, options);

    EXPECT_TRUE(res.transport_success);
    EXPECT_TRUE(res.ok());
    EXPECT_EQ(res.status, 200);
    EXPECT_EQ(received, body);
    EXPECT_EQ(res.body_bytes, body.size());
}

TEST_F(http_client_test, stream_multiple_chunks_preserves_data)
{
    const std::string chunk1 = "chunk-1:";
    const std::string chunk2 = "chunk-2:";
    const std::string chunk3 = "chunk-3";

    const std::string expected = chunk1 + chunk2 + chunk3;

    _server.get("/stream-chunks",
                [&](const hj::http::request &, hj::http::response &res) {
                    res.status = 200;

                    res.headers.set("Content-Type", "text/plain");
                    res.body = chunk1 + chunk2 + chunk3;
                });

    start_mock_server();
    hj::http::client client(_base_url);

    std::string received;
    std::size_t callback_count = 0;

    hj::http::stream_options options;
    options.on_data = [&](std::string_view data) {
        ++callback_count;
        received.append(data.data(), data.size());
        return true;
    };

    hj::http::request req;
    req.method = hj::http::method::get;
    req.path   = "/stream-chunks";

    auto res = client.stream(req, options);

    EXPECT_TRUE(res.ok());
    EXPECT_EQ(res.status, 200);

    EXPECT_EQ(received, expected);
    EXPECT_EQ(res.body_bytes, expected.size());

    EXPECT_GT(callback_count, 0u);
}

TEST_F(http_client_test, stream_response_headers)
{
    _server.get("/stream-headers",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 200;
                    res.headers.set("Content-Type", "text/event-stream");
                    res.headers.set("X-Request-ID", "stream-123");

                    res.body = "data: hello\n\n";
                });

    start_mock_server();
    hj::http::client client(_base_url);

    std::string received;

    hj::http::stream_options options;
    options.on_data = [&](std::string_view data) {
        received.append(data.data(), data.size());
        return true;
    };

    hj::http::request req;
    req.method = hj::http::method::get;
    req.path   = "/stream-headers";

    auto res = client.stream(req, options);

    ASSERT_TRUE(res.ok());

    EXPECT_EQ(res.status, 200);
    EXPECT_EQ(res.headers.get("Content-Type"), "text/event-stream");
    EXPECT_EQ(res.headers.get("content-type"), "text/event-stream");
    EXPECT_EQ(res.headers.get("X-Request-ID"), "stream-123");

    EXPECT_EQ(received, "data: hello\n\n");
}

TEST_F(http_client_test, stream_http_error_status)
{
    _server.get("/stream-500",
                [](const hj::http::request &, hj::http::response &res) {
                    res.status = 500;
                    res.body   = "internal error";
                });

    start_mock_server();
    hj::http::client client(_base_url);

    std::string received;

    hj::http::stream_options options;
    options.on_data = [&](std::string_view data) {
        received.append(data.data(), data.size());
        return true;
    };

    hj::http::request req;
    req.method = hj::http::method::get;
    req.path   = "/stream-500";

    auto res = client.stream(req, options);

    EXPECT_TRUE(res.transport_success);

    EXPECT_EQ(res.status, 500);
    EXPECT_FALSE(res.ok());

    EXPECT_EQ(res.error, hj::http::error::none);

    EXPECT_EQ(received, "internal error");
    EXPECT_EQ(res.body_bytes, std::string("internal error").size());
}

TEST_F(http_client_test, stream_post_request)
{
    const std::string request_body  = "request-body";
    const std::string response_body = "stream-response";

    std::string received_body;

    _server.post("/stream-post",
                 [&](const hj::http::request &req, hj::http::response &res) {
                     EXPECT_EQ(req.body, request_body);

                     res.status = 200;
                     res.body   = response_body;
                 });

    start_mock_server();
    hj::http::client client(_base_url);

    hj::http::stream_options options;
    options.on_data = [&](std::string_view data) {
        received_body.append(data.data(), data.size());
        return true;
    };

    hj::http::request req;
    req.method       = hj::http::method::post;
    req.path         = "/stream-post";
    req.body         = request_body;
    req.content_type = "text/plain";

    auto res = client.stream(req, options);

    EXPECT_TRUE(res.ok());
    EXPECT_EQ(res.status, 200);
    EXPECT_EQ(received_body, response_body);
    EXPECT_EQ(res.body_bytes, response_body.size());
}

TEST_F(http_client_test, stream_does_not_retry)
{
    std::atomic<int> request_count{0};

    _server.get("/stream-no-retry",
                [&](const hj::http::request &, hj::http::response &res) {
                    ++request_count;
                    res.status = 500;
                    res.body   = "failure";
                });

    hj::http::retry_policy policy;
    policy.max_retries   = 3;
    policy.initial_delay = std::chrono::milliseconds(1);

    hj::http::client_options client_options;
    client_options.retry = policy;

    start_mock_server();
    hj::http::client client(_base_url, std::move(client_options));

    hj::http::request req;
    req.method = hj::http::method::get;
    req.path   = "/stream-no-retry";

    std::string received;

    hj::http::stream_options options;
    options.on_data = [&](std::string_view data) {
        received.append(data.data(), data.size());
        return true;
    };

    auto res = client.stream(req, options);

    EXPECT_FALSE(res.ok());
    EXPECT_TRUE(res.transport_success);
    EXPECT_EQ(res.status, 500);

    EXPECT_EQ(request_count.load(), 1);
    EXPECT_EQ(received, "failure");
}

} // namespace hj::test