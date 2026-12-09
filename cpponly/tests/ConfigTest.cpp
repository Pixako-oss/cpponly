#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <cstdlib>
#include <stdexcept>

#include "cpponly/Config.hpp"
#include "cpponly/DotEnv.hpp"

TEST_CASE("dotenv parses comments, quotes and export") {
    const auto values = only::DotEnv::parse("# comment\nAPP_NAME=\"My App\"\nexport APP_PORT=9000\nEMPTY=\nURL=postgres://u:p@h/db?x=1 # note\nSINGLE='a # b'\nnot a pair\n");
    REQUIRE(values.at("APP_NAME") == "My App");
    REQUIRE(values.at("APP_PORT") == "9000");
    REQUIRE(values.at("EMPTY").empty());
    REQUIRE(values.at("URL") == "postgres://u:p@h/db?x=1");
    REQUIRE(values.at("SINGLE") == "a # b");
    REQUIRE(values.size() == 5);
}

TEST_CASE("config loads .env from an absolute root") {
    const auto config = only::Config::load(CPPONLY_FIXTURES);
    REQUIRE(config.get("APP_NAME") == "fixture");
    REQUIRE(config.root().is_absolute());
}

TEST_CASE("environment variables override .env values") {
    setenv("CPPONLY_TEST_KEY", "from-env", 1);
    const auto config = only::Config::fromMap({{"CPPONLY_TEST_KEY", "from-file"}});
    REQUIRE(config.get("CPPONLY_TEST_KEY") == "from-env");
    unsetenv("CPPONLY_TEST_KEY");
}

TEST_CASE("require fails with a clear message") {
    const auto config = only::Config::fromMap({});
    REQUIRE_THROWS_WITH(config.require("CPPONLY_MISSING_KEY"), "Missing required config key: CPPONLY_MISSING_KEY");
}

TEST_CASE("typed getters convert values") {
    const auto config = only::Config::fromMap({{"PORT", "8081"}, {"DEBUG", "true"}, {"BAD", "x"}});
    REQUIRE(config.getInt("PORT", 0) == 8081);
    REQUIRE(config.getBool("DEBUG", false));
    REQUIRE_THROWS_AS(config.getInt("BAD", 0), std::runtime_error);
}
