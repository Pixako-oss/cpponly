#include "cpponly/BeastServer.hpp"

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <atomic>
#include <fstream>
#include <functional>
#include <optional>
#include <thread>
#include <vector>

#include "cpponly/Bytes.hpp"
#include "cpponly/Log.hpp"
#include "cpponly/live/EventStream.hpp"

namespace only {

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace http = beast::http;
using tcp = asio::ip::tcp;

namespace {

Request toRequest(http::request<http::string_body>& message) {
    Request request(std::string(message.method_string()), std::string(message.target()));
    for (const auto& field : message) {
        request.addHeader(std::string(field.name_string()), std::string(field.value()));
    }
    request.setBody(std::move(message.body()));
    return request;
}

http::response<http::string_body> toMessage(Response response, unsigned version, bool keepAlive, bool head) {
    http::response<http::string_body> message{static_cast<http::status>(response.status()), version};
    for (const auto& [name, value] : response.headers()) {
        message.insert(name, value);
    }
    message.set(http::field::server, "cpponly");
    message.keep_alive(keepAlive);
    message.body() = response.takeBody();
    message.prepare_payload();
    if (head) {
        message.body().clear();
    }
    return message;
}

Response limitError(const beast::error_code& error, ServerLimits limits) {
    if (error == http::error::body_limit) {
        return Response::text("Payload Too Large: the request body is over the server limit of " + Bytes::format(limits.bodyBytes) + " (MAX_BODY_BYTES)", 413);
    }
    if (error == http::error::header_limit) {
        return Response::text("Request Header Fields Too Large: the headers are over the server limit of " + Bytes::format(limits.headerBytes) + " (MAX_HEADER_BYTES)", 431);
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

template <typename Parser>
asio::awaitable<beast::error_code> readRequest(beast::tcp_stream& stream, beast::flat_buffer& buffer, Parser& parser, ServerLimits limits) {
    stream.expires_after(limits.timeout);
    auto [error, bytes] = co_await http::async_read_header(stream, buffer, parser, asio::as_tuple(asio::use_awaitable));
    while (!error && !parser.is_done()) {
        stream.expires_after(limits.timeout);
        std::tie(error, bytes) = co_await http::async_read_some(stream, buffer, parser, asio::as_tuple(asio::use_awaitable));
    }
    co_return error;
}

asio::awaitable<bool> streamFile(beast::tcp_stream& stream, const Response& response, unsigned version, bool keepAlive, bool head, ServerLimits limits) {
    const auto& body = *response.fileBody();
    std::ifstream input(body.path, std::ios::binary);
    input.seekg(static_cast<std::streamoff>(body.offset));
    if (!input) {
        auto message = toMessage(Response::text("Not Found", 404), version, keepAlive, head);
        stream.expires_after(limits.timeout);
        auto [error, written] = co_await http::async_write(stream, message, asio::as_tuple(asio::use_awaitable));
        co_return !error;
    }
    http::response<http::empty_body> message{static_cast<http::status>(response.status()), version};
    for (const auto& [name, value] : response.headers()) {
        message.insert(name, value);
    }
    message.set(http::field::server, "cpponly");
    message.keep_alive(keepAlive);
    message.content_length(body.length);
    http::response_serializer<http::empty_body> serializer{message};
    stream.expires_after(limits.timeout);
    auto [headError, headBytes] = co_await http::async_write_header(stream, serializer, asio::as_tuple(asio::use_awaitable));
    if (headError || head) {
        co_return !headError;
    }
    std::vector<char> chunk(256 * 1024);
    auto remaining = body.length;
    while (remaining > 0) {
        input.read(chunk.data(), static_cast<std::streamsize>(std::min<std::uint64_t>(remaining, chunk.size())));
        const auto count = static_cast<std::size_t>(std::max<std::streamsize>(input.gcount(), 0));
        if (count == 0) {
            co_return false;
        }
        stream.expires_after(limits.timeout);
        auto [writeError, written] = co_await asio::async_write(stream, asio::buffer(chunk.data(), count), asio::as_tuple(asio::use_awaitable));
        if (writeError) {
            co_return false;
        }
        remaining -= count;
    }
    co_return true;
}

struct ServerState {
    Handler handler;
    ServerLimits limits;
    std::optional<asio::thread_pool> workers;
    std::atomic<std::size_t> inFlight = 0;
    std::atomic<bool> draining = false;
};

asio::awaitable<Response> runOnWorkers(ServerState& state, Request& request) {
    co_return state.handler(request);
}

asio::awaitable<void> serve(beast::tcp_stream stream, ServerState& state) {
    beast::flat_buffer buffer;
    buffer.reserve(64 * 1024);
    beast::error_code addressError;
    const auto remote = stream.socket().remote_endpoint(addressError);
    const auto address = addressError ? std::string() : remote.address().to_string();
    const auto limits = state.limits;
    for (;;) {
        http::request_parser<http::string_body> parser;
        parser.header_limit(static_cast<std::uint32_t>(limits.headerBytes));
        parser.body_limit(limits.bodyBytes);
        const auto readError = co_await readRequest(stream, buffer, parser, limits);
        if (readError == http::error::end_of_stream || readError == beast::error::timeout || readError == asio::error::eof || readError == asio::error::connection_reset || readError == asio::error::operation_aborted) {
            break;
        }
        if (readError) {
            auto message = toMessage(limitError(readError, limits), 11, false, false);
            co_await http::async_write(stream, message, asio::as_tuple(asio::use_awaitable));
            break;
        }
        auto request = parser.release();
        Request incoming = toRequest(request);
        incoming.setRemoteAddress(address);
        ++state.inFlight;
        Response response = Response::text("Internal Server Error", 500);
        try {
            if (state.workers) {
                response = co_await asio::co_spawn(state.workers->get_executor(), runOnWorkers(state, incoming), asio::use_awaitable);
            } else {
                response = state.handler(incoming);
            }
        } catch (const std::exception& error) {
            Log::error(std::string("Unhandled error: ") + error.what());
        }
        if (response.stream()) {
            --state.inFlight;
            co_await streamEvents(stream, response, request.version(), limits);
            break;
        }
        const bool keepAlive = request.keep_alive() && !state.draining;
        if (response.fileBody()) {
            const bool sent = co_await streamFile(stream, response, request.version(), keepAlive, request.method() == http::verb::head, limits);
            --state.inFlight;
            if (!sent || !keepAlive) {
                break;
            }
            continue;
        }
        auto message = toMessage(std::move(response), request.version(), keepAlive, request.method() == http::verb::head);
        stream.expires_after(limits.timeout);
        auto [writeError, writeBytes] = co_await http::async_write(stream, message, asio::as_tuple(asio::use_awaitable));
        --state.inFlight;
        if (writeError || !keepAlive) {
            break;
        }
    }
    beast::error_code ignored;
    stream.socket().shutdown(tcp::socket::shutdown_send, ignored);
}

asio::awaitable<void> accept(tcp::acceptor& acceptor, ServerState& state) {
    for (;;) {
        auto [error, socket] = co_await acceptor.async_accept(asio::make_strand(acceptor.get_executor()), asio::as_tuple(asio::use_awaitable));
        if (error == asio::error::operation_aborted || !acceptor.is_open()) {
            co_return;
        }
        if (error) {
            continue;
        }
        auto executor = socket.get_executor();
        asio::co_spawn(executor, serve(beast::tcp_stream(std::move(socket)), state), asio::detached);
    }
}

}

struct BeastServer::Impl {
    ServerState state;
    std::size_t threadCount = 1;
    std::chrono::seconds grace{10};
    asio::io_context io;
    std::optional<tcp::acceptor> acceptor;
    std::optional<asio::signal_set> signals;
    std::optional<asio::steady_timer> drainTimer;
    std::chrono::steady_clock::time_point deadline;
    std::vector<std::thread> threads;
    std::vector<std::function<void()>> hooks;
    unsigned short boundPort = 0;

    void checkDrained() {
        if (state.inFlight == 0 || std::chrono::steady_clock::now() >= deadline) {
            io.stop();
            return;
        }
        drainTimer->expires_after(std::chrono::milliseconds(25));
        drainTimer->async_wait([this](const beast::error_code& error) { if (!error) { checkDrained(); } });
    }
};

BeastServer::BeastServer(ServerLimits limits, std::size_t threads, std::size_t workers, std::chrono::seconds grace) : impl(std::make_unique<Impl>()) {
    impl->state.limits = limits;
    impl->threadCount = threads == 0 ? std::max<std::size_t>(1, std::thread::hardware_concurrency()) : threads;
    impl->grace = grace;
    if (workers > 0) {
        impl->state.workers.emplace(workers);
    }
}

BeastServer::~BeastServer() {
    stop();
}

void BeastServer::start(const std::string& host, unsigned short port, Handler handler) {
    impl->state.handler = std::move(handler);
    const tcp::endpoint endpoint{asio::ip::make_address(host), port};
    impl->acceptor.emplace(impl->io);
    impl->acceptor->open(endpoint.protocol());
    impl->acceptor->set_option(asio::socket_base::reuse_address(true));
    impl->acceptor->bind(endpoint);
    impl->acceptor->listen(asio::socket_base::max_listen_connections);
    impl->boundPort = impl->acceptor->local_endpoint().port();
    impl->signals.emplace(impl->io, SIGINT, SIGTERM);
    impl->signals->async_wait([this](const beast::error_code& error, int) { if (!error) { shutdown(); } });
    asio::co_spawn(impl->io, accept(*impl->acceptor, impl->state), asio::detached);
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
    impl->threads.clear();
    if (impl->state.workers) {
        impl->state.workers->join();
    }
}

void BeastServer::stop() {
    impl->io.stop();
    if (impl->state.workers) {
        impl->state.workers->stop();
    }
    wait();
}

unsigned short BeastServer::port() const {
    return impl->boundPort;
}

void BeastServer::onShutdown(std::function<void()> hook) {
    impl->hooks.push_back(std::move(hook));
}

void BeastServer::shutdown() {
    asio::post(impl->io, [this] {
        if (impl->state.draining.exchange(true)) {
            return;
        }
        beast::error_code ignored;
        if (impl->acceptor) {
            impl->acceptor->close(ignored);
        }
        if (impl->signals) {
            impl->signals->cancel(ignored);
        }
        for (const auto& hook : impl->hooks) {
            try {
                hook();
            } catch (const std::exception& error) {
                Log::error(std::string("Shutdown hook failed: ") + error.what());
            }
        }
        impl->deadline = std::chrono::steady_clock::now() + impl->grace;
        impl->drainTimer.emplace(impl->io);
        impl->checkDrained();
    });
}

}
