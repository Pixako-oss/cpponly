#pragma once

#include <cstddef>
#include <exception>
#include <memory>
#include <vector>

#include "cpponly/Config.hpp"
#include "cpponly/Container.hpp"
#include "cpponly/Middleware.hpp"
#include "cpponly/Router.hpp"
#include "cpponly/Server.hpp"
#include "cpponly/View.hpp"
#include "cpponly/live/Broadcaster.hpp"
#include "cpponly/live/LiveReload.hpp"

namespace only {

class App {
public:
    explicit App(Config config);

    Router& router();
    View& view();
    const Config& config() const;
    Container& services();
    live::Broadcaster& live();
    App& enableLive();
    App& use(std::shared_ptr<Middleware> middleware);
    Response handle(Request& request);
    void listen();
    void listen(Server& server);

private:
    Response run(Request& request, std::size_t index);
    Response dispatch(Request& request);
    Response notFound(Request& request);
    Response serverError(const std::exception& error) const;

    Config settings;
    Router routes;
    View views;
    std::vector<std::shared_ptr<Middleware>> middleware;
    Container container;
    std::shared_ptr<live::Broadcaster> broadcaster = std::make_shared<live::Broadcaster>();
    std::unique_ptr<live::LiveReload> reloader;
};

}
