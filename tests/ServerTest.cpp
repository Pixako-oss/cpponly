#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <atomic>
#include <catch2/catch_test_macros.hpp>
#include <future>
#include <thread>

#include "cpponly/App.hpp"
#include "cpponly/BeastServer.hpp"

namespace {

namespace beast = boost::beast;
namespace http = beast::http;
using tcp = boost::asio::ip::tcp;

http::response<http::string_body> send(unsigned short port, http::verb method, const std::string& target, const std::string& body = "") {
    boost::asio::io_context io;
    tcp::socket socket(io);
    socket.connect({boost::asio::ip::make_address("127.0.0.1"), port});
    http::request<http::string_body> request{method, target, 11};
    request.set(http::field::host, "localhost");
    request.body() = body;
    request.prepare_payload();
    http::write(socket, request);
    beast::flat_buffer buffer;
    http::response_parser<http::string_body> parser;
    parser.skip(method == http::verb::head);
    http::read(socket, buffer, parser);
    return parser.release();
}

}

TEST_CASE("the Beast server serves the app over real HTTP") {
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app.router().get("/", [](only::Request& request) { return only::Response::text("hello " + request.query("name").value_or("world")); });
    app.router().post("/echo", [](only::Request& request) { return only::Response::text(request.body()); });
    only::ServerLimits limits;
    limits.bodyBytes = 16;
    only::BeastServer server(limits, 2);
    server.start("127.0.0.1", 0, [&app](only::Request& request) { return app.handle(request); });
    const auto port = server.port();

    const auto home = send(port, http::verb::get, "/?name=cpponly");
    REQUIRE(home.result_int() == 200);
    REQUIRE(home.body() == "hello cpponly");

    const auto plain = send(port, http::verb::get, "/");
    REQUIRE(plain.body() == "hello world");

    const auto missing = send(port, http::verb::get, "/missing");
    REQUIRE(missing.result_int() == 404);

    const auto head = send(port, http::verb::head, "/");
    REQUIRE(head.result_int() == 200);
    REQUIRE(head.body().empty());
    REQUIRE(head[http::field::content_length] == "11");

    const auto echo = send(port, http::verb::post, "/echo", "short");
    REQUIRE(echo.body() == "short");

    const auto tooLarge = send(port, http::verb::post, "/echo", std::string(64, 'x'));
    REQUIRE(tooLarge.result_int() == 413);

    server.stop();
}

TEST_CASE("handlers run on the worker pool and see the client address") {
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    std::atomic<std::thread::id> handlerThread;
    app.router().get("/ip", [&handlerThread](only::Request& request) { handlerThread = std::this_thread::get_id(); return only::Response::text(request.remoteAddress()); });
    only::BeastServer server({}, 1, 2);
    server.start("127.0.0.1", 0, [&app](only::Request& request) { return app.handle(request); });
    REQUIRE(send(server.port(), http::verb::get, "/ip").body() == "127.0.0.1");
    REQUIRE(handlerThread.load() != std::this_thread::get_id());
    server.stop();
}

TEST_CASE("graceful shutdown finishes in-flight requests and runs hooks") {
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app.router().get("/slow", [](only::Request&) { std::this_thread::sleep_for(std::chrono::milliseconds(300)); return only::Response::text("done"); });
    only::BeastServer server({}, 2, 2, std::chrono::seconds(5));
    std::atomic<bool> hookRan = false;
    server.onShutdown([&hookRan] { hookRan = true; });
    server.start("127.0.0.1", 0, [&app](only::Request& request) { return app.handle(request); });
    const auto port = server.port();
    auto pending = std::async(std::launch::async, [port] { return send(port, http::verb::get, "/slow"); });
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    const auto started = std::chrono::steady_clock::now();
    server.shutdown();
    server.wait();
    const auto response = pending.get();
    REQUIRE(response.result_int() == 200);
    REQUIRE(response.body() == "done");
    REQUIRE_FALSE(response.keep_alive());
    REQUIRE(hookRan);
    REQUIRE(std::chrono::steady_clock::now() - started < std::chrono::seconds(3));
    boost::asio::io_context io;
    tcp::socket socket(io);
    boost::system::error_code error;
    socket.connect({boost::asio::ip::make_address("127.0.0.1"), port}, error);
    REQUIRE(error);
}
