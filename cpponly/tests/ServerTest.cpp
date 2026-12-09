#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <catch2/catch_test_macros.hpp>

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
