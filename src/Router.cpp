#include "cpponly/Router.hpp"

#include <algorithm>

namespace only {

Router& Router::get(std::string pattern, Handler handler) {
    return add("GET", std::move(pattern), std::move(handler));
}

Router& Router::post(std::string pattern, Handler handler) {
    return add("POST", std::move(pattern), std::move(handler));
}

Router& Router::put(std::string pattern, Handler handler) {
    return add("PUT", std::move(pattern), std::move(handler));
}

Router& Router::patch(std::string pattern, Handler handler) {
    return add("PATCH", std::move(pattern), std::move(handler));
}

Router& Router::del(std::string pattern, Handler handler) {
    return add("DELETE", std::move(pattern), std::move(handler));
}

Router& Router::add(std::string method, std::string pattern, Handler handler) {
    routes.push_back(Route{std::move(method), split(prefix + "/" + pattern), std::move(handler), groupMiddleware});
    return *this;
}

Router& Router::group(const std::string& path, MiddlewareList middleware, const std::function<void(Router&)>& define) {
    const auto savedPrefix = prefix;
    const auto savedMiddleware = groupMiddleware;
    prefix += "/" + path;
    groupMiddleware.insert(groupMiddleware.end(), middleware.begin(), middleware.end());
    try {
        define(*this);
    } catch (...) {
        prefix = savedPrefix;
        groupMiddleware = savedMiddleware;
        throw;
    }
    prefix = savedPrefix;
    groupMiddleware = savedMiddleware;
    return *this;
}

RouteMatch Router::match(const std::string& method, const std::string& path) const {
    RouteMatch result;
    const std::string wanted = method == "HEAD" ? "GET" : method;
    const auto segments = split(path);
    for (const auto& route : routes) {
        std::unordered_map<std::string, std::string> params;
        if (!matches(route, segments, params)) {
            continue;
        }
        if (route.method == wanted) {
            result.handler = &route.handler;
            result.middleware = &route.middleware;
            result.params = std::move(params);
            return result;
        }
        if (std::find(result.allowed.begin(), result.allowed.end(), route.method) == result.allowed.end()) {
            result.allowed.push_back(route.method);
        }
    }
    if (std::find(result.allowed.begin(), result.allowed.end(), "GET") != result.allowed.end()) {
        result.allowed.push_back("HEAD");
    }
    return result;
}

std::vector<std::string> Router::split(std::string_view path) {
    std::vector<std::string> segments;
    while (!path.empty()) {
        const auto slash = path.find('/');
        if (slash != 0) {
            segments.emplace_back(path.substr(0, slash));
        }
        if (slash == std::string_view::npos) {
            break;
        }
        path.remove_prefix(slash + 1);
    }
    return segments;
}

bool Router::matches(const Route& route, const std::vector<std::string>& segments, std::unordered_map<std::string, std::string>& params) {
    if (route.segments.size() != segments.size()) {
        return false;
    }
    for (std::size_t i = 0; i < segments.size(); ++i) {
        const std::string& expected = route.segments.at(i);
        if (expected.size() > 2 && expected.front() == '{' && expected.back() == '}') {
            params[expected.substr(1, expected.size() - 2)] = segments.at(i);
        } else if (expected != segments.at(i)) {
            return false;
        }
    }
    return true;
}

}
