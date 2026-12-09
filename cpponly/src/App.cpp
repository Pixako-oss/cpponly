#include "cpponly/App.hpp"

#include <algorithm>

#include "cpponly/BeastServer.hpp"
#include "cpponly/Log.hpp"

namespace only {

App::App(Config config) : settings(std::move(config)), views(settings.root() / settings.get("VIEW_PATH", "views")) {
    views.share("app_name", settings.get("APP_NAME", "cpponly"));
}

Router& App::router() {
    return routes;
}

View& App::view() {
    return views;
}

const Config& App::config() const {
    return settings;
}

App& App::use(std::shared_ptr<Middleware> value) {
    middleware.push_back(std::move(value));
    return *this;
}

Response App::handle(Request& request) {
    try {
        return run(request, 0);
    } catch (const std::exception& error) {
        Log::error(request.method() + " " + request.path() + " failed: " + error.what());
        return serverError(error);
    }
}

void App::listen() {
    ServerLimits limits;
    limits.bodyBytes = static_cast<std::size_t>(settings.getInt("MAX_BODY_BYTES", 1024 * 1024));
    limits.headerBytes = static_cast<std::size_t>(settings.getInt("MAX_HEADER_BYTES", 8 * 1024));
    limits.timeout = std::chrono::seconds(settings.getInt("REQUEST_TIMEOUT", 30));
    BeastServer server(limits, static_cast<std::size_t>(settings.getInt("APP_THREADS", 0)));
    listen(server);
}

void App::listen(Server& server) {
    const auto host = settings.get("APP_HOST", "127.0.0.1");
    server.start(host, static_cast<unsigned short>(settings.getInt("APP_PORT", 8080)), [this](Request& request) { return handle(request); });
    Log::info("Listening on http://" + host + ":" + std::to_string(server.port()));
    server.wait();
}

Response App::run(Request& request, std::size_t index) {
    if (index == middleware.size()) {
        return dispatch(request);
    }
    return middleware.at(index)->handle(request, [this, index](Request& next) { return run(next, index + 1); });
}

Response App::dispatch(Request& request) {
    auto match = routes.match(request.method(), request.path());
    if (match.handler != nullptr) {
        request.setParams(std::move(match.params));
        return (*match.handler)(request);
    }
    if (!match.allowed.empty()) {
        std::string allow;
        for (const auto& method : match.allowed) {
            allow += allow.empty() ? method : ", " + method;
        }
        Response response = Response::text("Method Not Allowed", 405);
        response.header("Allow", allow);
        return response;
    }
    return notFound(request);
}

Response App::notFound(Request&) {
    if (views.exists("404")) {
        return views.render("404", nlohmann::json::object(), 404);
    }
    return Response::text("Not Found", 404);
}

Response App::serverError(const std::exception& error) const {
    if (settings.isProduction()) {
        return Response::text("Internal Server Error", 500);
    }
    return Response::text(std::string("Internal Server Error\n\n") + error.what(), 500);
}

}
