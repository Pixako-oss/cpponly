#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <stdexcept>

#include "cpponly/View.hpp"

TEST_CASE("views escape HTML by default") {
    only::View view(std::filesystem::path(CPPONLY_FIXTURES) / "views");
    view.share("app_name", "Test");
    const auto html = view.renderToString("hello", {{"name", "<script>alert(1)</script>"}});
    REQUIRE(html.find("<script>") == std::string::npos);
    REQUIRE(html.find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("views support layouts and shared data") {
    only::View view(std::filesystem::path(CPPONLY_FIXTURES) / "views");
    view.share("app_name", "Shared");
    const auto html = view.renderToString("hello", {{"name", "Ada"}});
    REQUIRE(html.find("<title>Shared</title>") != std::string::npos);
    REQUIRE(html.find("<p>Hello Ada</p>") != std::string::npos);
}

TEST_CASE("view names cannot escape the view root") {
    only::View view(std::filesystem::path(CPPONLY_FIXTURES) / "views");
    REQUIRE_THROWS_AS(view.renderToString("../.env"), std::invalid_argument);
    REQUIRE_THROWS_AS(view.renderToString("/etc/passwd"), std::invalid_argument);
    REQUIRE_FALSE(view.exists("../views/hello"));
}

TEST_CASE("views render regardless of the working directory") {
    const auto previous = std::filesystem::current_path();
    only::View view(std::filesystem::path(CPPONLY_FIXTURES) / "views");
    view.share("app_name", "Test");
    std::filesystem::current_path(std::filesystem::temp_directory_path());
    const auto html = view.renderToString("hello", {{"name", "Ada"}});
    std::filesystem::current_path(previous);
    REQUIRE(html.find("Hello Ada") != std::string::npos);
}
