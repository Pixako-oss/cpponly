#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "cpponly/Handler.hpp"
#include "cpponly/Middleware.hpp"

namespace only {

using MiddlewareList = std::vector<std::shared_ptr<Middleware>>;

struct RouteMatch {
    const Handler* handler = nullptr;
    const MiddlewareList* middleware = nullptr;
    std::unordered_map<std::string, std::string> params;
    std::vector<std::string> allowed;
};

class Router {
public:
    Router& get(std::string pattern, Handler handler);
    Router& post(std::string pattern, Handler handler);
    Router& put(std::string pattern, Handler handler);
    Router& patch(std::string pattern, Handler handler);
    Router& del(std::string pattern, Handler handler);
    Router& add(std::string method, std::string pattern, Handler handler);
    Router& group(const std::string& prefix, MiddlewareList middleware, const std::function<void(Router&)>& define);
    RouteMatch match(const std::string& method, const std::string& path) const;

    template <class Controller>
    static Handler action(std::shared_ptr<Controller> controller, Response (Controller::*method)(Request&)) {
        return [controller, method](Request& request) { return ((*controller).*method)(request); };
    }

private:
    struct Route {
        std::string method;
        std::vector<std::string> segments;
        Handler handler;
        MiddlewareList middleware;
    };

    static std::vector<std::string> split(std::string_view path);
    static bool matches(const Route& route, const std::vector<std::string>& segments, std::unordered_map<std::string, std::string>& params);

    std::vector<Route> routes;
    std::string prefix;
    MiddlewareList groupMiddleware;
};

}
