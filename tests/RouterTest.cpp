#include <catch2/catch_test_macros.hpp>

#include "cpponly/Router.hpp"

namespace {

only::Response ok(only::Request&) {
    return only::Response::text("ok");
}

}

TEST_CASE("router matches the root path") {
    only::Router router;
    router.get("/", ok);
    REQUIRE(router.match("GET", "/").handler != nullptr);
    REQUIRE(router.match("GET", "/missing").handler == nullptr);
}

TEST_CASE("router extracts path parameters") {
    only::Router router;
    router.get("/users/{id}/posts/{post}", ok);
    const auto match = router.match("GET", "/users/42/posts/7");
    REQUIRE(match.handler != nullptr);
    REQUIRE(match.params.at("id") == "42");
    REQUIRE(match.params.at("post") == "7");
}

TEST_CASE("router reports allowed methods when only the method differs") {
    only::Router router;
    router.get("/items", ok).post("/items", ok);
    const auto match = router.match("DELETE", "/items");
    REQUIRE(match.handler == nullptr);
    REQUIRE(match.allowed == std::vector<std::string>{"GET", "POST", "HEAD"});
}

TEST_CASE("router treats HEAD as GET and ignores trailing slashes") {
    only::Router router;
    router.get("/about", ok);
    REQUIRE(router.match("HEAD", "/about").handler != nullptr);
    REQUIRE(router.match("GET", "/about/").handler != nullptr);
}

TEST_CASE("router binds controller member functions") {
    struct Controller {
        only::Response show(only::Request& request) { return only::Response::text("item " + request.param("id").value_or("")); }
    };
    only::Router router;
    router.get("/items/{id}", only::Router::action(std::make_shared<Controller>(), &Controller::show));
    only::Request request("GET", "/items/5");
    auto match = router.match("GET", request.path());
    request.setParams(match.params);
    REQUIRE((*match.handler)(request).body() == "item 5");
}
