#include "Routes.hpp"

#include <cpponly/Auth.hpp>
#include <cpponly/RateLimitMiddleware.hpp>
#include <cpponly/db/Database.hpp>
#include <memory>

#include "controllers/AuthController.hpp"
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
    auto& router = app.router();
    router.get("/", only::Router::action(home, &HomeController::index));
    router.post("/greet", only::Router::action(home, &HomeController::greet));
    router.post("/click", only::Router::action(home, &HomeController::click));
    router.post("/messages", only::Router::action(home, &HomeController::message));
    router.get("/healthz", [](only::Request&) { return only::Response::text("ok"); });
    if (!guestbook) {
        return;
    }
    auto auth = std::make_shared<AuthController>(app.view());
    router.get("/login", only::Router::action(auth, &AuthController::showLogin));
    router.get("/register", only::Router::action(auth, &AuthController::showRegister));
    router.group("", {std::make_shared<only::RateLimitMiddleware>(10, std::chrono::minutes(1), "auth")}, [&auth](only::Router& limited) {
        limited.post("/login", only::Router::action(auth, &AuthController::login));
        limited.post("/register", only::Router::action(auth, &AuthController::registerUser));
    });
    router.group("", {std::make_shared<only::RequireAuthMiddleware>("/login")}, [&auth](only::Router& members) {
        members.get("/account", only::Router::action(auth, &AuthController::account));
        members.post("/logout", only::Router::action(auth, &AuthController::logout));
    });
}

}
