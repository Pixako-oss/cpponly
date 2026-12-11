#include "cpponly/App.hpp"

#include <algorithm>

#include "cpponly/BeastServer.hpp"
#include "cpponly/HttpError.hpp"
#include "cpponly/Session.hpp"
#include "cpponly/UrlCodec.hpp"
#include "cpponly/Validator.hpp"
#include "cpponly/Log.hpp"

namespace only {

App::App(Config config) : settings(std::move(config)), views(settings.root() / settings.get("VIEW_PATH", "views"), settings.getBool("VIEW_CACHE", settings.isProduction())) {
    views.share("app_name", settings.get("APP_NAME", "cpponly"));
    views.setManifest(settings.root() / "public" / "build" / "manifest.json");
    container.instance<Config>(std::make_shared<Config>(settings));
    container.instance<live::Broadcaster>(broadcaster);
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

Container& App::services() {
    return container;
}

live::Broadcaster& App::live() {
    return *broadcaster;
}

App& App::enableLive() {
    auto hub = broadcaster;
    hub->setStreamLimit(static_cast<std::size_t>(settings.getInt("LIVE_MAX_STREAMS", 1000)));
    routes.get("/_live", [hub](Request& request) { return hub->subscribe(request); });
    routes.get("/_cpponly/live.js", [](Request&) { Response response(200, live::Broadcaster::clientScript(), "text/javascript; charset=utf-8"); response.header("Cache-Control", "no-cache"); return response; });
    if (!settings.isProduction() && settings.getBool("LIVE_RELOAD", true) && !reloader) {
        reloader = std::make_unique<live::LiveReload>(*broadcaster, std::vector<std::filesystem::path>{views.root(), settings.root() / "public"});
    }
    return *this;
}

App& App::use(std::shared_ptr<Middleware> value) {
    middleware.push_back(std::move(value));
    return *this;
}

Response App::handle(Request& request) {
    if (settings.getBool("TRUST_PROXY", false)) {
        if (const auto forwarded = request.header("X-Forwarded-For")) {
            const auto comma = forwarded->rfind(',');
            auto address = comma == std::string::npos ? *forwarded : forwarded->substr(comma + 1);
            address.erase(0, address.find_first_not_of(' '));
            request.setRemoteAddress(address);
        }
    }
    return guarded(request, [this, &request] { return run(request, 0); });
}

Response App::guarded(Request& request, const std::function<Response()>& action) {
    try {
        return action();
    } catch (const ValidationError& error) {
        return invalid(request, error);
    } catch (const HttpError& error) {
        if (error.status() == 404) {
            return notFound(request);
        }
        if (request.wantsJson()) {
            return Response::json({{"message", error.what()}}, error.status());
        }
        return Response::text(error.what(), error.status());
    } catch (const std::exception& error) {
        Log::error(request.method() + " " + request.path() + " failed: " + error.what());
        return serverError(request, error);
    }
}

Response App::invalid(Request& request, const ValidationError& error) {
    if (request.wantsJson() || request.session() == nullptr) {
        return Response::json({{"message", error.what()}, {"errors", error.errors()}}, 422);
    }
    request.session()->flash("errors", error.errors());
    request.session()->flash("old", error.old());
    return Response::redirect(backPath(request), 303);
}

std::string App::backPath(const Request& request) {
    const auto referer = request.header("Referer");
    const auto host = request.header("Host");
    if (!referer || !host) {
        return "/";
    }
    for (const std::string scheme : {"http://", "https://"}) {
        const auto origin = scheme + *host;
        if (referer->rfind(origin, 0) == 0) {
            const auto rest = referer->substr(origin.size());
            if (rest.empty()) {
                return "/";
            }
            if (UrlCodec::isLocalPath(rest)) {
                return rest;
            }
        }
    }
    return "/";
}

void App::listen() {
    ServerLimits limits;
    limits.bodyBytes = static_cast<std::size_t>(settings.getBytes("MAX_BODY_BYTES", 1024 * 1024));
    limits.headerBytes = static_cast<std::size_t>(settings.getBytes("MAX_HEADER_BYTES", 8 * 1024));
    limits.timeout = std::chrono::seconds(settings.getInt("REQUEST_TIMEOUT", 30));
    BeastServer server(limits, static_cast<std::size_t>(settings.getInt("APP_THREADS", 0)), static_cast<std::size_t>(settings.getInt("WORKER_THREADS", 0)), std::chrono::seconds(settings.getInt("SHUTDOWN_GRACE", 10)));
    listen(server);
}

void App::listen(Server& server) {
    const auto host = settings.get("APP_HOST", "127.0.0.1");
    auto hub = broadcaster;
    server.onShutdown([hub] { Log::info("Shutting down"); hub->closeAll(); });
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

Response App::runRoute(Request& request, const RouteMatch& match, std::size_t index) {
    if (match.middleware == nullptr || index == match.middleware->size()) {
        return (*match.handler)(request);
    }
    return match.middleware->at(index)->handle(request, [this, &match, index](Request& next) { return runRoute(next, match, index + 1); });
}

Response App::dispatch(Request& request) {
    auto match = routes.match(request.method(), request.path());
    if (match.handler != nullptr) {
        request.setParams(std::move(match.params));
        return guarded(request, [this, &request, &match] { return runRoute(request, match, 0); });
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

Response App::notFound(Request& request) {
    if (request.wantsJson()) {
        return Response::json({{"message", "Not Found"}}, 404);
    }
    if (views.exists("404")) {
        return views.render(request, "404", nlohmann::json::object(), 404);
    }
    return Response::text("Not Found", 404);
}

Response App::serverError(Request& request, const std::exception& error) const {
    if (!settings.isProduction()) {
        return Response::text(std::string("Internal Server Error\n\n") + error.what(), 500);
    }
    if (request.wantsJson()) {
        return Response::json({{"message", "Server Error"}}, 500);
    }
    if (views.exists("500")) {
        try {
            return views.render("500", nlohmann::json::object(), 500);
        } catch (const std::exception& renderError) {
            Log::error(std::string("500 page failed: ") + renderError.what());
        }
    }
    return Response::text("Internal Server Error", 500);
}

}
