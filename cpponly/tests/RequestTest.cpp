#include <catch2/catch_test_macros.hpp>

#include "cpponly/HttpError.hpp"
#include "cpponly/Request.hpp"
#include "cpponly/UrlCodec.hpp"

TEST_CASE("request without a query string has no query values") {
    only::Request request("GET", "/");
    REQUIRE(request.path() == "/");
    REQUIRE(request.queries().empty());
    REQUIRE_FALSE(request.query("page").has_value());
}

TEST_CASE("request path excludes the query string") {
    only::Request request("GET", "/search?q=c%2B%2B+web&page=2");
    REQUIRE(request.path() == "/search");
    REQUIRE(request.query("q") == "c++ web");
    REQUIRE(request.query("page") == "2");
}

TEST_CASE("request decodes percent-encoded paths but keeps plus signs") {
    only::Request request("GET", "/a%20b+c");
    REQUIRE(request.path() == "/a b+c");
}

TEST_CASE("headers are case-insensitive") {
    only::Request request("GET", "/");
    request.setHeader("Content-Type", "text/html");
    REQUIRE(request.header("content-type") == "text/html");
}

TEST_CASE("cookies are parsed from the cookie header") {
    only::Request request("GET", "/");
    request.setHeader("Cookie", "a=1; session=abc.def; b=2");
    REQUIRE(request.cookie("session") == "abc.def");
    REQUIRE_FALSE(request.cookie("missing").has_value());
}

TEST_CASE("form input is read from urlencoded and json bodies") {
    only::Request form("POST", "/");
    form.setHeader("Content-Type", "application/x-www-form-urlencoded");
    form.setBody("name=Ada+Lovelace&_token=x");
    REQUIRE(form.input("name") == "Ada Lovelace");
    only::Request json("POST", "/");
    json.setHeader("Content-Type", "application/json");
    json.setBody(R"({"name":"Ada","age":36})");
    REQUIRE(json.input("name") == "Ada");
    REQUIRE(json.input("age") == "36");
    only::Request broken("POST", "/");
    broken.setHeader("Content-Type", "application/json");
    broken.setBody("name=Ada");
    REQUIRE_THROWS_AS(broken.input("name"), only::HttpError);
}

TEST_CASE("url decoding leaves invalid escapes alone") {
    REQUIRE(only::UrlCodec::decode("%zz%4", false) == "%zz%4");
    REQUIRE(only::UrlCodec::decode("%41", false) == "A");
}
