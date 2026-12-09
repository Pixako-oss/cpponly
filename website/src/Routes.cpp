#include "Routes.hpp"

#include <cpponly/db/Database.hpp>
#include <memory>

#include "controllers/HomeController.hpp"

namespace website {

void registerServices(only::App& app) {
    auto& services = app.services();
    services.instance<ClickCounter>(std::make_shared<ClickCounter>());
    if (!app.config().get("DB_DATABASE").empty()) {
        only::db::Database::setDefault(only::db::Database::mysql(app.config()));
        services.singleton<GuestbookService>([&app](only::Container&) { return std::make_shared<GuestbookService>(app.view(), app.live()); });
    }
}

void registerRoutes(only::App& app) {
    auto& services = app.services();
    auto guestbook = services.has<GuestbookService>() ? services.get<GuestbookService>() : nullptr;
    auto home = std::make_shared<HomeController>(app.view(), app.live(), services.get<ClickCounter>(), guestbook);
    app.router().get("/", only::Router::action(home, &HomeController::index));
    app.router().post("/greet", only::Router::action(home, &HomeController::greet));
    app.router().post("/click", only::Router::action(home, &HomeController::click));
    app.router().post("/messages", only::Router::action(home, &HomeController::message));
    app.router().get("/healthz", [](only::Request&) { return only::Response::text("ok"); });
}

}
