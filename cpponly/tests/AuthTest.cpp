#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <thread>

#include "cpponly/AccessLogMiddleware.hpp"
#include "cpponly/App.hpp"
#include "cpponly/Auth.hpp"
#include "cpponly/MemorySessionStore.hpp"
#include "cpponly/Password.hpp"
#include "cpponly/RateLimitMiddleware.hpp"
#include "cpponly/SessionMiddleware.hpp"

namespace {

std::string cookieOf(const only::Response& response, const std::string& fallback) {
    const auto header = response.findHeader("set-cookie");
    return header ? header->substr(0, header->find(';')) : fallback;
}

std::unique_ptr<only::App> makeApp(std::shared_ptr<only::MemorySessionStore> store) {
    auto app = std::make_unique<only::App>(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app->use(std::make_shared<only::SessionMiddleware>(store, only::Signer(std::string(32, 'k')), false));
    app->router().post("/login", [](only::Request& request) { only::Auth::login(request, "7"); return only::Response::redirect("/account/home", 303); });
    app->router().post("/logout", [](only::Request& request) { only::Auth::logout(request); return only::Response::redirect("/", 303); });
    app->router().group("/account", {std::make_shared<only::RequireAuthMiddleware>()}, [](only::Router& router) {
        router.get("/home", [](only::Request& request) { return only::Response::text("user " + only::Auth::id(request).value_or("")); });
    });
    app->router().get("/open", [](only::Request&) { return only::Response::text("open"); });
    return app;
}

}

TEST_CASE("passwords hash with a random salt and verify in constant time") {
    const only::PasswordCost cheap{10, 8, 1};
    const auto hash = only::Password::hash("correct horse", cheap);
    REQUIRE(hash.rfind("scrypt$10$8$1$", 0) == 0);
    REQUIRE(hash != only::Password::hash("correct horse", cheap));
    REQUIRE(only::Password::verify("correct horse", hash));
    REQUIRE_FALSE(only::Password::verify("wrong horse", hash));
    REQUIRE_FALSE(only::Password::verify("correct horse", "scrypt$10$8$1$zz$zz"));
    REQUIRE_FALSE(only::Password::verify("correct horse", "plain"));
    REQUIRE(only::Password::needsRehash(hash));
    REQUIRE_FALSE(only::Password::needsRehash(hash, cheap));
}

TEST_CASE("login regenerates the session id and guards route groups") {
    auto store = std::make_shared<only::MemorySessionStore>();
    auto app = makeApp(store);
    only::Request guest("GET", "/account/home");
    const auto redirected = app->handle(guest);
    REQUIRE(redirected.status() == 303);
    REQUIRE(redirected.findHeader("location") == "/login");
    const auto guestCookie = cookieOf(redirected, "");
    REQUIRE_FALSE(guestCookie.empty());

    only::Request login("POST", "/login");
    login.setHeader("Cookie", guestCookie);
    const auto loggedIn = app->handle(login);
    const auto userCookie = cookieOf(loggedIn, "");
    REQUIRE_FALSE(userCookie.empty());
    REQUIRE(userCookie != guestCookie);

    only::Request stale("GET", "/account/home");
    stale.setHeader("Cookie", guestCookie);
    REQUIRE(app->handle(stale).status() == 303);

    only::Request member("GET", "/account/home");
    member.setHeader("Cookie", userCookie);
    REQUIRE(app->handle(member).body() == "user 7");

    only::Request logout("POST", "/logout");
    logout.setHeader("Cookie", userCookie);
    app->handle(logout);
    only::Request after("GET", "/account/home");
    after.setHeader("Cookie", userCookie);
    REQUIRE(app->handle(after).status() == 303);
}

TEST_CASE("json clients get 401 from protected routes") {
    auto app = makeApp(std::make_shared<only::MemorySessionStore>());
    only::Request request("GET", "/account/home");
    request.setHeader("Accept", "application/json");
    REQUIRE(app->handle(request).status() == 401);
}

TEST_CASE("reading a session without changes does not write a new cookie") {
    auto store = std::make_shared<only::MemorySessionStore>();
    auto app = makeApp(store);
    only::Request open("GET", "/open");
    const auto response = app->handle(open);
    REQUIRE_FALSE(response.findHeader("set-cookie").has_value());
    REQUIRE(store->size() == 0);
}

TEST_CASE("rate limits answer 429 with Retry-After once the window is full") {
    auto app = std::make_unique<only::App>(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app->use(std::make_shared<only::AccessLogMiddleware>());
    app->router().group("", {std::make_shared<only::RateLimitMiddleware>(2, std::chrono::seconds(60), "login")}, [](only::Router& router) {
        router.post("/login", [](only::Request&) { return only::Response::text("ok"); });
    });
    const auto hit = [&app](const std::string& address) {
        only::Request request("POST", "/login");
        request.setRemoteAddress(address);
        return app->handle(request);
    };
    REQUIRE(hit("10.0.0.1").status() == 200);
    const auto second = hit("10.0.0.1");
    REQUIRE(second.findHeader("x-ratelimit-remaining") == "0");
    const auto blocked = hit("10.0.0.1");
    REQUIRE(blocked.status() == 429);
    REQUIRE(blocked.findHeader("retry-after").has_value());
    REQUIRE(hit("10.0.0.2").status() == 200);
}

TEST_CASE("trusted proxies set the client address from X-Forwarded-For") {
    auto app = std::make_unique<only::App>(only::Config::fromMap({{"APP_ENV", "production"}, {"TRUST_PROXY", "true"}}, CPPONLY_FIXTURES));
    app->router().get("/ip", [](only::Request& request) { return only::Response::text(request.remoteAddress()); });
    only::Request request("GET", "/ip");
    request.setRemoteAddress("127.0.0.1");
    request.setHeader("X-Forwarded-For", "6.6.6.6, 203.0.113.9");
    REQUIRE(app->handle(request).body() == "203.0.113.9");
}
