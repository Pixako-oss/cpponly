#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>

#include "cpponly/App.hpp"
#include "cpponly/Auth.hpp"
#include "cpponly/MemorySessionStore.hpp"
#include "cpponly/Password.hpp"
#include "cpponly/SecureHeadersMiddleware.hpp"
#include "cpponly/SessionMiddleware.hpp"
#include "cpponly/StaticFilesMiddleware.hpp"
#include "cpponly/UrlCodec.hpp"
#include "cpponly/Validator.hpp"
#include "cpponly/db/Database.hpp"
#include "cpponly/live/Broadcaster.hpp"

namespace {

class IdleConnection : public only::db::Connection {
public:
    only::db::Result run(const std::string&, const std::vector<only::db::Value>&) override {
        return {};
    }

    bool healthy() override {
        return true;
    }
};

std::string cookieOf(const only::Response& response) {
    const auto header = response.findHeader("set-cookie");
    return header ? header->substr(0, header->find(';')) : "";
}

std::unique_ptr<only::App> makeAuthApp() {
    auto app = std::make_unique<only::App>(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app->use(std::make_shared<only::SessionMiddleware>(std::make_shared<only::MemorySessionStore>(), only::Signer(std::string(32, 'k')), false));
    app->router().get("/remember", [](only::Request& request) { request.session()->put("_intended", request.query("to").value_or("")); return only::Response::text("ok"); });
    app->router().get("/back", [](only::Request& request) { return only::Auth::intended(request, "/home"); });
    return app;
}

std::string intendedLocation(const std::string& target) {
    auto app = makeAuthApp();
    only::Request remember("GET", "/remember?to=" + target);
    const auto cookie = cookieOf(app->handle(remember));
    only::Request back("GET", "/back");
    back.setHeader("Cookie", cookie);
    return app->handle(back).findHeader("location").value_or("");
}

}

TEST_CASE("only same-site paths count as local redirect targets") {
    REQUIRE(only::UrlCodec::isLocalPath("/account"));
    REQUIRE(only::UrlCodec::isLocalPath("/"));
    REQUIRE_FALSE(only::UrlCodec::isLocalPath(""));
    REQUIRE_FALSE(only::UrlCodec::isLocalPath("//evil.example"));
    REQUIRE_FALSE(only::UrlCodec::isLocalPath("/\\evil.example"));
    REQUIRE_FALSE(only::UrlCodec::isLocalPath("https://evil.example"));
    REQUIRE_FALSE(only::UrlCodec::isLocalPath("/a\r\nSet-Cookie: x=1"));
}

TEST_CASE("intended redirects stay on the site") {
    REQUIRE(intendedLocation("%2Faccount%2Fsettings") == "/account/settings");
    REQUIRE(intendedLocation("%2F%5Cevil.example") == "/home");
    REQUIRE(intendedLocation("%2F%2Fevil.example") == "/home");
}

TEST_CASE("validation redirects ignore backslash referers") {
    auto app = std::make_unique<only::App>(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app->router().post("/form", [](only::Request&) -> only::Response { throw only::ValidationError({{"name", {"required"}}}, {}); });
    app->use(std::make_shared<only::SessionMiddleware>(std::make_shared<only::MemorySessionStore>(), only::Signer(std::string(32, 'k')), false));
    only::Request post("POST", "/form");
    post.setHeader("Host", "localhost");
    post.setHeader("Referer", "http://localhost/\\evil.example");
    REQUIRE(app->handle(post).findHeader("location") == "/");
}

TEST_CASE("password checks without a stored hash still do the work and fail") {
    const auto hash = only::Password::hash("secret", {10, 8, 1});
    REQUIRE(only::Password::check("secret", hash));
    REQUIRE_FALSE(only::Password::check("wrong", hash));
    REQUIRE_FALSE(only::Password::check("secret", std::nullopt));
}

TEST_CASE("repeated request headers are merged instead of dropped") {
    only::Request request("GET", "/");
    request.addHeader("Cookie", "a=1");
    request.addHeader("cookie", "b=2");
    request.addHeader("X-Forwarded-For", "1.1.1.1");
    request.addHeader("X-Forwarded-For", "2.2.2.2");
    REQUIRE(request.cookie("b") == "2");
    REQUIRE(request.header("x-forwarded-for") == "1.1.1.1, 2.2.2.2");
}

TEST_CASE("static files hide dotfiles but allow dots inside names") {
    const auto root = std::filesystem::temp_directory_path() / "cpponly-static-dotfiles";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / ".well-known");
    std::ofstream(root / ".env") << "APP_KEY=secret";
    std::ofstream(root / "app..min.js") << "ok";
    std::ofstream(root / ".well-known" / "security.txt") << "contact";
    only::StaticFilesMiddleware middleware(root);
    const auto next = [](only::Request&) { return only::Response::text("next", 404); };
    only::Request hidden("GET", "/.env");
    only::Request dotted("GET", "/app..min.js");
    only::Request wellKnown("GET", "/.well-known/security.txt");
    only::Request escape("GET", "/../etc/passwd");
    REQUIRE(middleware.handle(hidden, next).status() == 404);
    REQUIRE(middleware.handle(dotted, next).body() == "ok");
    REQUIRE(middleware.handle(wellKnown, next).body() == "contact");
    REQUIRE(middleware.handle(escape, next).status() == 404);
    std::filesystem::remove_all(root);
}

TEST_CASE("secure headers add HSTS only when asked") {
    const auto next = [](only::Request&) { return only::Response::text("ok"); };
    only::SecureHeadersMiddleware plain;
    only::Request first("GET", "/");
    REQUIRE_FALSE(plain.handle(first, next).findHeader("strict-transport-security").has_value());
    only::SecureHeadersMiddleware strict;
    strict.strictTransport(std::chrono::hours(24 * 365));
    only::Request second("GET", "/");
    REQUIRE(strict.handle(second, next).findHeader("strict-transport-security") == "max-age=31536000; includeSubDomains");
}

TEST_CASE("live streams are capped and free their slot when closed") {
    only::live::Broadcaster hub;
    hub.setStreamLimit(1);
    only::Request request("GET", "/_live");
    auto first = hub.subscribe(request);
    REQUIRE(first.stream() != nullptr);
    const auto refused = hub.subscribe(request);
    REQUIRE(refused.status() == 503);
    REQUIRE(refused.findHeader("retry-after") == "5");
    first.stream()->close();
    REQUIRE(hub.subscribe(request).stream() != nullptr);
}

TEST_CASE("an exhausted database pool fails after its timeout") {
    only::db::Database database([] { return std::make_unique<IdleConnection>(); }, 1, std::chrono::milliseconds(50));
    REQUIRE_THROWS_AS(database.transaction([&database](only::db::Executor&) { database.run("SELECT 1"); }), std::runtime_error);
    REQUIRE_NOTHROW(database.run("SELECT 1"));
}
