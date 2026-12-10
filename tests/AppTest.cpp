#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <stdexcept>

#include "cpponly/App.hpp"

namespace {

std::unique_ptr<only::App> makeApp(const std::string& environment) {
    auto app = std::make_unique<only::App>(only::Config::fromMap({{"APP_ENV", environment}}, CPPONLY_FIXTURES));
    app->router().get("/", [](only::Request&) { return only::Response::text("home"); });
    app->router().post("/", [](only::Request&) { return only::Response::text("posted"); });
    app->router().get("/boom", [](only::Request&) -> only::Response { throw std::runtime_error("secret detail"); });
    return app;
}

}

TEST_CASE("a query string still matches the route") {
    auto app = makeApp("production");
    only::Request request("GET", "/?a=1");
    const auto response = app->handle(request);
    REQUIRE(response.status() == 200);
    REQUIRE(response.body() == "home");
}

TEST_CASE("unknown paths return a real 404 with the 404 view") {
    auto app = makeApp("production");
    only::Request request("GET", "/missing");
    const auto response = app->handle(request);
    REQUIRE(response.status() == 404);
    REQUIRE(response.body().find("<h1>404</h1>") != std::string::npos);
}

TEST_CASE("wrong methods return 405 with an Allow header") {
    auto app = makeApp("production");
    only::Request request("DELETE", "/");
    const auto response = app->handle(request);
    REQUIRE(response.status() == 405);
    REQUIRE(response.findHeader("allow") == "GET, POST, HEAD");
}

TEST_CASE("errors become a 500 without details in production") {
    auto app = makeApp("production");
    only::Request request("GET", "/boom");
    const auto response = app->handle(request);
    REQUIRE(response.status() == 500);
    REQUIRE(response.body().find("secret detail") == std::string::npos);
}

TEST_CASE("errors show details outside production") {
    auto app = makeApp("local");
    only::Request request("GET", "/boom");
    REQUIRE(app->handle(request).body().find("secret detail") != std::string::npos);
}
