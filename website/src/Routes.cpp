#include "Routes.hpp"

#include <memory>

#include "controllers/HomeController.hpp"

namespace website {

void registerRoutes(only::App& app) {
    auto home = std::make_shared<HomeController>(app.view());
    app.router().get("/", only::Router::action(home, &HomeController::index));
    app.router().post("/greet", only::Router::action(home, &HomeController::greet));
    app.router().get("/healthz", [](only::Request&) { return only::Response::text("ok"); });
}

}
