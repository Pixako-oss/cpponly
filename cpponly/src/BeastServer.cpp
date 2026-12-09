#include "cpponly/BeastServer.hpp"

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <optional>
#include <thread>
#include <vector>

#include "cpponly/Log.hpp"
#include "cpponly/live/EventStream.hpp"

namespace only {

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace http = beast::http;
using tcp = asio::ip::tcp;

namespace {

Request toRequest(const http::request<http::string_body>& message) {
    Request request(std::string(message.method_string()), std::string(message.target()));
    for (const auto& field : message) {
        request.setHeader(std::string(field.name_string()), std::string(field.value()));
    }
    request.setBody(message.body());
    return request;
}

http::response<http::string_body> toMessage(const Response& response, unsigned version, bool keepAlive, bool head) {
    http::response<http::string_body> message{static_cast<http::status>(response.status()), version};
    for (const auto& [name, value] : response.headers()) {
        message.insert(name, value);
    }
    message.set(http::field::server, "cpponly");
    message.keep_alive(keepAlive);
    message.body() = response.body();
    message.prepare_payload();
    if (head) {
        message.body().clear();
    }
    return message;
}

Response limitError(const beast::error_code& error) {
    if (error == http::error::body_limit) {
        return Response::text("Payload Too Large", 413);
    }
    if (error == http::error::header_limit) {
        return Response::text("Request Header Fields Too Large", 431);
    }
    return Response::text("Bad Request", 400);
}

asio::awaitable<void> streamEvents(beast::tcp_stream& stream, const Response& response, unsigned version, ServerLimits limits) {
    http::response<http::empty_body> head{static_cast<http::status>(response.status()), version};
    for (const auto& [name, value] : response.headers()) {
        head.insert(name, value);
    }
    head.set(http::field::server, "cpponly");
    head.keep_alive(false);
    http::response_serializer<http::empty_body> serializer{head};
    stream.expires_after(limits.timeout);
    auto [headError, headBytes] = co_await http::async_write_header(stream, serializer, asio::as_tuple(asio::use_awaitable));
    const auto events = response.stream();
    if (headError) {
        events->close();
        co_return;
    }
    auto executor = co_await asio::this_coro::executor;
    auto timer = std::make_shared<asio::steady_timer>(executor);
    auto pending = std::make_shared<bool>(false);
    events->onWake([timer, pending, executor] { asio::post(executor, [timer, pending] { *pending = true; timer->cancel(); }); });
    for (;;) {
        bool failed = false;
        for (const auto& frame : events->drain()) {
            stream.expires_after(limits.timeout);
            auto [writeError, written] = co_await asio::async_write(stream, asio::buffer(frame), asio::as_tuple(asio::use_awaitable));
            if (writeError) {
                failed = true;
                break;
            }
        }
        if (failed || events->closed()) {
            break;
        }
        if (*pending) {
            *pending = false;
            continue;
        }
        stream.expires_never();
        timer->expires_after(std::chrono::seconds(15));
        auto [waitError] = co_await timer->async_wait(asio::as_tuple(asio::use_awaitable));
        if (!waitError) {
            stream.expires_after(limits.timeout);
            static const std::string ping = ": ping\n\n";
            auto [pingError, pinged] = co_await asio::async_write(stream, asio::buffer(ping), asio::as_tuple(asio::use_awaitable));
            if (pingError) {
                break;
            }
        }
    }
    events->onWake(nullptr);
    events->close();
}

asio::awaitable<void> serve(beast::tcp_stream stream, const Handler& handler, ServerLimits limits) {
    beast::flat_buffer buffer;
    for (;;) {
        http::request_parser<http::string_body> parser;
        parser.header_limit(static_cast<std::uint32_t>(limits.headerBytes));
        parser.body_limit(limits.bodyBytes);
        stream.expires_after(limits.timeout);
        auto [readError, readBytes] = co_await http::async_read(stream, buffer, parser, asio::as_tuple(asio::use_awaitable));
        if (readError == http::error::end_of_stream || readError == beast::error::timeout || readError == asio::error::eof || readError == asio::error::connection_reset) {
            break;
        }
        if (readError) {
            auto message = toMessage(limitError(readError), 11, false, false);
            co_await http::async_write(stream, message, asio::as_tuple(asio::use_awaitable));
            break;
        }
        auto request = parser.release();
        const bool keepAlive = request.keep_alive();
        Request incoming = toRequest(request);
        Response response = Response::text("Internal Server Error", 500);
        try {
            response = handler(incoming);
        } catch (const std::exception& error) {
            Log::error(std::string("Unhandled error: ") + error.what());
        }
        if (response.stream()) {
            co_await streamEvents(stream, response, request.version(), limits);
            break;
        }
        auto message = toMessage(response, request.version(), keepAlive, request.method() == http::verb::head);
        stream.expires_after(limits.timeout);
        auto [writeError, writeBytes] = co_await http::async_write(stream, message, asio::as_tuple(asio::use_awaitable));
        if (writeError || !keepAlive) {
            break;
        }
    }
    beast::error_code ignored;
    stream.socket().shutdown(tcp::socket::shutdown_send, ignored);
}

asio::awaitable<void> accept(tcp::acceptor& acceptor, const Handler& handler, ServerLimits limits) {
    for (;;) {
        auto [error, socket] = co_await acceptor.async_accept(asio::make_strand(acceptor.get_executor()), asio::as_tuple(asio::use_awaitable));
        if (error == asio::error::operation_aborted || !acceptor.is_open()) {
            co_return;
        }
        if (error) {
            continue;
        }
        auto executor = socket.get_executor();
        asio::co_spawn(executor, serve(beast::tcp_stream(std::move(socket)), handler, limits), asio::detached);
    }
}

}

struct BeastServer::Impl {
    ServerLimits limits;
    std::size_t threadCount;
    asio::io_context io;
    std::optional<tcp::acceptor> acceptor;
    std::optional<asio::signal_set> signals;
    std::vector<std::thread> threads;
    Handler handler;
    unsigned short boundPort = 0;
};

BeastServer::BeastServer(ServerLimits limits, std::size_t threads) : impl(std::make_unique<Impl>()) {
    impl->limits = limits;
    impl->threadCount = threads == 0 ? std::max<std::size_t>(1, std::thread::hardware_concurrency()) : threads;
}

BeastServer::~BeastServer() {
    stop();
}

void BeastServer::start(const std::string& host, unsigned short port, Handler handler) {
    impl->handler = std::move(handler);
    const tcp::endpoint endpoint{asio::ip::make_address(host), port};
    impl->acceptor.emplace(impl->io);
    impl->acceptor->open(endpoint.protocol());
    impl->acceptor->set_option(asio::socket_base::reuse_address(true));
    impl->acceptor->bind(endpoint);
    impl->acceptor->listen(asio::socket_base::max_listen_connections);
    impl->boundPort = impl->acceptor->local_endpoint().port();
    impl->signals.emplace(impl->io, SIGINT, SIGTERM);
    impl->signals->async_wait([this](const beast::error_code& error, int) { if (!error) { impl->io.stop(); } });
    asio::co_spawn(impl->io, accept(*impl->acceptor, impl->handler, impl->limits), asio::detached);
    for (std::size_t i = 0; i < impl->threadCount; ++i) {
        impl->threads.emplace_back([this] { impl->io.run(); });
    }
}

void BeastServer::wait() {
    for (auto& thread : impl->threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

void BeastServer::stop() {
    impl->io.stop();
    wait();
}

unsigned short BeastServer::port() const {
    return impl->boundPort;
}

}
