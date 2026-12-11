#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <thread>

#include "cpponly/App.hpp"
#include "cpponly/BeastServer.hpp"
#include "cpponly/Bytes.hpp"
#include "cpponly/HttpError.hpp"
#include "cpponly/Random.hpp"
#include "cpponly/Validator.hpp"
#include "cpponly/uploads/ChunkedUploads.hpp"

namespace {

namespace beast = boost::beast;
namespace http = beast::http;
using tcp = boost::asio::ip::tcp;

std::filesystem::path scratch() {
    const auto path = std::filesystem::temp_directory_path() / ("cpponly-uploads-" + only::Random::token(6));
    std::filesystem::create_directories(path);
    return path;
}

int status(const std::function<void()>& action) {
    try {
        action();
    } catch (const only::HttpError& error) {
        return error.status();
    }
    return 0;
}

std::string slurp(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

}

TEST_CASE("sizes parse with units and format for people") {
    REQUIRE(only::Bytes::parse("1048576") == 1048576);
    REQUIRE(only::Bytes::parse("64M") == 64ULL * 1024 * 1024);
    REQUIRE(only::Bytes::parse("50G") == 50ULL * 1024 * 1024 * 1024);
    REQUIRE(only::Bytes::parse("50 GB") == 50ULL * 1024 * 1024 * 1024);
    REQUIRE(only::Bytes::parse("1.5gib") == 1536ULL * 1024 * 1024);
    REQUIRE(only::Bytes::parse("2T") == 2ULL * 1024 * 1024 * 1024 * 1024);
    REQUIRE_THROWS(only::Bytes::parse("lots"));
    REQUIRE_THROWS(only::Bytes::parse("5X"));
    REQUIRE(only::Bytes::format(50ULL * 1024 * 1024 * 1024) == "50 GB");
    REQUIRE(only::Bytes::format(1536ULL * 1024 * 1024) == "1.5 GB");
    REQUIRE(only::Bytes::format(512) == "512 B");
    REQUIRE(only::Config::fromMap({{"LIMIT", "50G"}}).getBytes("LIMIT", 0) == 50ULL * 1024 * 1024 * 1024);
    REQUIRE(only::Config::fromMap({}).getBytes("LIMIT", 7) == 7);
}

TEST_CASE("chunked uploads append in order, belong to one owner and resume") {
    const auto root = scratch();
    only::uploads::ChunkedUploads uploads(root / "staging", 10, 4);
    REQUIRE_THROWS_AS(uploads.begin("1", "big.bin", 11), only::ValidationError);
    REQUIRE_THROWS_AS(uploads.begin("1", "empty.bin", 0), only::ValidationError);
    const auto started = uploads.begin("1", "notes.txt", 10);
    REQUIRE(started.received == 0);
    REQUIRE(started.chunk == 4);
    REQUIRE(uploads.append(started.id, "1", 0, "abcd").received == 4);
    REQUIRE(status([&] { uploads.append(started.id, "1", 0, "abcd"); }) == 409);
    REQUIRE(status([&] { uploads.append(started.id, "2", 4, "efgh"); }) == 404);
    REQUIRE(status([&] { uploads.append(started.id, "1", 4, "efghi"); }) == 400);
    REQUIRE(status([&] { uploads.status("../../etc/passwd", "1"); }) == 404);
    REQUIRE_THROWS_AS(uploads.take(started.id, "1"), only::ValidationError);
    REQUIRE(uploads.status(started.id, "1").received == 4);
    uploads.append(started.id, "1", 4, "efgh");
    REQUIRE(uploads.append(started.id, "1", 8, "ij").toJson()["complete"] == true);
    {
        auto done = uploads.take(started.id, "1");
        REQUIRE(done.size() == 10);
        REQUIRE(done.filename() == "notes.txt");
        done.moveTo(root / "kept.txt");
    }
    REQUIRE(slurp(root / "kept.txt") == "abcdefghij");
    REQUIRE(status([&] { uploads.status(started.id, "1"); }) == 404);
    const auto dropped = uploads.begin("1", "dropped.txt", 3);
    {
        uploads.append(dropped.id, "1", 0, "xyz");
        auto unused = uploads.take(dropped.id, "1");
    }
    const auto cancelled = uploads.begin("1", "cancel.txt", 3);
    uploads.cancel(cancelled.id, "1");
    uploads.begin("1", "stale.txt", 3);
    REQUIRE(uploads.prune(std::chrono::seconds(3600)) == 0);
    REQUIRE(uploads.prune(std::chrono::seconds(-1)) == 2);
    REQUIRE(std::filesystem::is_empty(root / "staging"));
    std::filesystem::remove_all(root);
}

TEST_CASE("file responses stream from disk with keep-alive and HEAD") {
    const auto root = scratch();
    std::string content;
    for (int i = 0; i < 300000; ++i) {
        content += static_cast<char>('a' + i % 26);
    }
    std::ofstream(root / "data.bin", std::ios::binary) << content;
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app.router().get("/file", [&root](only::Request&) { return only::Response::file({root / "data.bin", 10, 290000}, "application/octet-stream"); });
    app.router().get("/gone", [&root](only::Request&) { return only::Response::file({root / "missing.bin", 0, 5}, "application/octet-stream"); });
    only::BeastServer server({}, 2);
    server.start("127.0.0.1", 0, [&app](only::Request& request) { return app.handle(request); });
    boost::asio::io_context io;
    tcp::socket socket(io);
    socket.connect({boost::asio::ip::make_address("127.0.0.1"), server.port()});
    beast::flat_buffer buffer;
    for (const auto method : {http::verb::get, http::verb::head, http::verb::get}) {
        http::request<http::empty_body> request{method, "/file", 11};
        request.set(http::field::host, "localhost");
        http::write(socket, request);
        http::response_parser<http::string_body> parser;
        parser.body_limit(1024 * 1024);
        parser.skip(method == http::verb::head);
        http::read(socket, buffer, parser);
        const auto response = parser.release();
        REQUIRE(response.result_int() == 200);
        REQUIRE(response[http::field::content_length] == "290000");
        REQUIRE(response.body() == (method == http::verb::head ? std::string() : content.substr(10, 290000)));
    }
    http::request<http::empty_body> gone{http::verb::get, "/gone", 11};
    gone.set(http::field::host, "localhost");
    http::write(socket, gone);
    http::response<http::string_body> missing;
    http::read(socket, buffer, missing);
    REQUIRE(missing.result_int() == 404);
    server.stop();
    std::filesystem::remove_all(root);
}

TEST_CASE("the request timeout counts idle time, not the whole body") {
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app.router().post("/echo", [](only::Request& request) { return only::Response::text(std::to_string(request.body().size())); });
    only::ServerLimits limits;
    limits.timeout = std::chrono::seconds(1);
    only::BeastServer server(limits, 2);
    server.start("127.0.0.1", 0, [&app](only::Request& request) { return app.handle(request); });
    boost::asio::io_context io;
    tcp::socket socket(io);
    socket.connect({boost::asio::ip::make_address("127.0.0.1"), server.port()});
    const std::string head = "POST /echo HTTP/1.1\r\nHost: localhost\r\nContent-Length: 30\r\n\r\n";
    boost::asio::write(socket, boost::asio::buffer(head));
    for (int i = 0; i < 3; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(600));
        boost::asio::write(socket, boost::asio::buffer(std::string(10, 'x')));
    }
    beast::flat_buffer buffer;
    http::response<http::string_body> response;
    http::read(socket, buffer, response);
    REQUIRE(response.result_int() == 200);
    REQUIRE(response.body() == "30");
    server.stop();
}
