#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <thread>

#include "cpponly/App.hpp"
#include "cpponly/BeastServer.hpp"
#include "cpponly/live/Broadcaster.hpp"
#include "cpponly/live/LiveReload.hpp"

namespace {

namespace beast = boost::beast;
namespace http = beast::http;
namespace asio = boost::asio;
using tcp = asio::ip::tcp;

std::string readUntil(tcp::socket& socket, std::string& buffer, const std::string& needle) {
    std::array<char, 1024> chunk{};
    while (buffer.find(needle) == std::string::npos) {
        const auto read = socket.read_some(asio::buffer(chunk));
        buffer.append(chunk.data(), read);
    }
    return buffer;
}

}

TEST_CASE("event frames follow the server-sent events format") {
    only::live::EventStream stream;
    stream.push("patch", "line one\nline two");
    const auto frames = stream.drain();
    REQUIRE(frames.size() == 1);
    REQUIRE(frames.front() == "event: patch\ndata: line one\ndata: line two\n\n");
    REQUIRE(stream.drain().empty());
}

TEST_CASE("slow subscribers are closed instead of growing without bound") {
    only::live::EventStream stream(2);
    stream.push("a", "1");
    stream.push("a", "2");
    REQUIRE_FALSE(stream.closed());
    stream.push("a", "3");
    REQUIRE(stream.closed());
}

TEST_CASE("broadcasts reach only the subscribed channels") {
    only::live::Broadcaster hub;
    auto news = hub.open({"news"});
    auto chat = hub.open({"chat"});
    hub.patch("news", "headline", "<b>hi</b>");
    REQUIRE(news->drain().front().find("\"target\":\"headline\"") != std::string::npos);
    REQUIRE(chat->drain().empty());
    REQUIRE(hub.subscribers("news") == 1);
    news.reset();
    REQUIRE(hub.subscribers("news") == 0);
    REQUIRE(only::live::Broadcaster::isChannelName("room:42"));
    REQUIRE_FALSE(only::live::Broadcaster::isChannelName("bad channel"));
}

TEST_CASE("live updates stream to a browser over a real connection") {
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app.enableLive();
    only::BeastServer server({}, 2);
    server.start("127.0.0.1", 0, [&app](only::Request& request) { return app.handle(request); });

    asio::io_context io;
    tcp::socket socket(io);
    socket.connect({asio::ip::make_address("127.0.0.1"), server.port()});
    const std::string request = "GET /_live?channels=counter HTTP/1.1\r\nHost: localhost\r\nAccept: text/event-stream\r\n\r\n";
    asio::write(socket, asio::buffer(request));
    std::string received;
    readUntil(socket, received, "event: ready");
    REQUIRE(received.find("HTTP/1.1 200") == 0);
    REQUIRE(received.find("Content-Type: text/event-stream") != std::string::npos);

    for (int i = 0; i < 100 && app.live().subscribers("counter") == 0; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    app.live().patch("counter", "count", "7");
    readUntil(socket, received, "\"html\":\"7\"");
    REQUIRE(received.find("event: patch") != std::string::npos);

    app.live().reload();
    readUntil(socket, received, "event: reload");
    socket.close();
    server.stop();
}

TEST_CASE("the live client script is served") {
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app.enableLive();
    only::Request request("GET", "/_cpponly/live.js");
    const auto response = app.handle(request);
    REQUIRE(response.status() == 200);
    REQUIRE(response.body().find("EventSource") != std::string::npos);
}

TEST_CASE("file changes trigger a reload broadcast") {
    const auto directory = std::filesystem::temp_directory_path() / ("cpponly-reload-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(directory);
    std::ofstream(directory / "a.html") << "one";
    only::live::Broadcaster hub;
    auto stream = hub.open({"_system"});
    only::live::LiveReload reload(hub, {directory}, std::chrono::milliseconds(20));
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    std::ofstream(directory / "b.html") << "two";
    bool reloaded = false;
    for (int i = 0; i < 100 && !reloaded; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        for (const auto& frame : stream->drain()) {
            reloaded = reloaded || frame.find("event: reload") != std::string::npos;
        }
    }
    REQUIRE(reloaded);
}
