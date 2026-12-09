#include <catch2/catch_test_macros.hpp>
#include <memory>

#include "cpponly/App.hpp"
#include "cpponly/CsrfMiddleware.hpp"
#include "cpponly/MemorySessionStore.hpp"
#include "cpponly/SecureHeadersMiddleware.hpp"
#include "cpponly/Session.hpp"
#include "cpponly/SessionMiddleware.hpp"
#include "cpponly/StaticFilesMiddleware.hpp"

namespace {

const std::string key(32, 'k');

std::unique_ptr<only::App> makeApp() {
    auto app = std::make_unique<only::App>(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app->use(std::make_shared<only::SecureHeadersMiddleware>());
    app->use(std::make_shared<only::StaticFilesMiddleware>(std::filesystem::path(CPPONLY_FIXTURES) / "public"));
    app->use(std::make_shared<only::SessionMiddleware>(std::make_shared<only::MemorySessionStore>(), only::Signer(key), true));
    app->use(std::make_shared<only::CsrfMiddleware>());
    app->router().get("/form", [](only::Request& request) { return only::Response::text(request.attribute("csrf_token").value_or("")); });
    app->router().post("/form", [](only::Request& request) { return only::Response::text("saved " + request.input("name").value_or("")); });
    app->router().get("/count", [](only::Request& request) { auto* session = request.session(); const int count = std::stoi(session->get("count").value_or("0")) + 1; session->put("count", std::to_string(count)); return only::Response::text(std::to_string(count)); });
    return app;
}

std::string sessionCookie(const only::Response& response) {
    const auto header = response.findHeader("set-cookie").value_or("");
    return header.substr(0, header.find(';'));
}

}

TEST_CASE("session cookies are signed, HttpOnly, Secure and SameSite") {
    auto app = makeApp();
    only::Request request("GET", "/count");
    const auto response = app->handle(request);
    const auto header = response.findHeader("set-cookie").value_or("");
    REQUIRE(header.find("cpponly_session=") == 0);
    REQUIRE(header.find("HttpOnly") != std::string::npos);
    REQUIRE(header.find("Secure") != std::string::npos);
    REQUIRE(header.find("SameSite=Lax") != std::string::npos);
}

TEST_CASE("sessions persist between requests and reject tampering") {
    auto app = makeApp();
    only::Request first("GET", "/count");
    const auto cookie = sessionCookie(app->handle(first));
    only::Request second("GET", "/count");
    second.setHeader("Cookie", cookie);
    REQUIRE(app->handle(second).body() == "2");
    only::Request forged("GET", "/count");
    forged.setHeader("Cookie", cookie + "0");
    REQUIRE(app->handle(forged).body() == "1");
}

TEST_CASE("POST without a CSRF token is rejected with 419") {
    auto app = makeApp();
    only::Request request("POST", "/form");
    request.setHeader("Content-Type", "application/x-www-form-urlencoded");
    request.setBody("name=Ada");
    REQUIRE(app->handle(request).status() == 419);
}

TEST_CASE("POST with the session CSRF token succeeds") {
    auto app = makeApp();
    only::Request page("GET", "/form");
    const auto pageResponse = app->handle(page);
    only::Request submit("POST", "/form");
    submit.setHeader("Cookie", sessionCookie(pageResponse));
    submit.setHeader("Content-Type", "application/x-www-form-urlencoded");
    submit.setBody("name=Ada&_token=" + pageResponse.body());
    const auto response = app->handle(submit);
    REQUIRE(response.status() == 200);
    REQUIRE(response.body() == "saved Ada");
}

TEST_CASE("secure headers are added to every response") {
    auto app = makeApp();
    only::Request request("GET", "/missing");
    const auto response = app->handle(request);
    REQUIRE(response.findHeader("X-Content-Type-Options") == "nosniff");
    REQUIRE(response.findHeader("X-Frame-Options") == "DENY");
    REQUIRE(response.findHeader("Content-Security-Policy").has_value());
}

TEST_CASE("static files are served from public only") {
    auto app = makeApp();
    only::Request css("GET", "/site.css");
    const auto response = app->handle(css);
    REQUIRE(response.status() == 200);
    REQUIRE(response.findHeader("content-type") == "text/css; charset=utf-8");
    only::Request traversal("GET", "/%2e%2e/.env");
    REQUIRE(app->handle(traversal).status() == 404);
}

TEST_CASE("memory sessions expire after their lifetime") {
    only::MemorySessionStore store(std::chrono::seconds(0));
    store.save(only::Session("abc", {{"k", "v"}}));
    REQUIRE(store.load("abc") == nullptr);
    REQUIRE(store.size() == 0);
    only::MemorySessionStore lasting;
    lasting.save(only::Session("abc", {{"k", "v"}}));
    REQUIRE(lasting.load("abc")->get("k") == "v");
}
