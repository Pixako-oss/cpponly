#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <atomic>
#include <thread>

#include "cpponly/App.hpp"
#include "cpponly/StaticFilesMiddleware.hpp"
#include "cpponly/View.hpp"

namespace {

std::filesystem::path scratch(const std::string& name) {
    const auto directory = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);
    return directory;
}

void write(const std::filesystem::path& file, const std::string& content) {
    std::ofstream(file, std::ios::binary | std::ios::trunc) << content;
}

}

TEST_CASE("cached views render the same output and reload only when disabled") {
    const auto root = scratch("cpponly-view-cache");
    write(root / "page.html", "v1 {{ name }}");
    only::View cached(root, true);
    only::View fresh(root, false);
    REQUIRE(cached.renderToString("page", {{"name", "a"}}) == "v1 a");
    REQUIRE(fresh.renderToString("page", {{"name", "a"}}) == "v1 a");
    write(root / "page.html", "v2 {{ name }}");
    REQUIRE(cached.renderToString("page", {{"name", "b"}}) == "v1 b");
    REQUIRE(fresh.renderToString("page", {{"name", "b"}}) == "v2 b");
    cached.setCache(false);
    REQUIRE(cached.renderToString("page", {{"name", "c"}}) == "v2 c");
    std::filesystem::remove_all(root);
}

TEST_CASE("cached views are safe to render from many threads") {
    const auto root = scratch("cpponly-view-threads");
    write(root / "layout.html", "<main>{% block body %}{% endblock %}</main>");
    write(root / "page.html", "{% extends \"layout.html\" %}{% block body %}{{ n }}{% endblock %}");
    only::View view(root, true);
    std::vector<std::thread> threads;
    std::atomic<int> wrong = 0;
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&view, &wrong, t] { for (int i = 0; i < 200; ++i) { if (view.renderToString("page", {{"n", t * 1000 + i}}) != "<main>" + std::to_string(t * 1000 + i) + "</main>") { ++wrong; } } });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    REQUIRE(wrong == 0);
    std::filesystem::remove_all(root);
}

TEST_CASE("static files carry an ETag and answer 304 when unchanged") {
    const auto root = scratch("cpponly-static-cache");
    write(root / "app.css", "body{color:red}");
    only::StaticFilesMiddleware middleware(root);
    const auto next = [](only::Request&) { return only::Response::text("next", 404); };
    only::Request first("GET", "/app.css");
    const auto response = middleware.handle(first, next);
    REQUIRE(response.status() == 200);
    REQUIRE(response.body() == "body{color:red}");
    const auto etag = response.findHeader("etag").value_or("");
    REQUIRE(etag.size() > 2);
    only::Request conditional("GET", "/app.css");
    conditional.setHeader("If-None-Match", "\"other\", W/" + etag);
    const auto notModified = middleware.handle(conditional, next);
    REQUIRE(notModified.status() == 304);
    REQUIRE(notModified.body().empty());
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    write(root / "app.css", "body{color:blue;}");
    only::Request changed("GET", "/app.css");
    changed.setHeader("If-None-Match", etag);
    const auto updated = middleware.handle(changed, next);
    REQUIRE(updated.status() == 200);
    REQUIRE(updated.body() == "body{color:blue;}");
    REQUIRE(updated.findHeader("etag") != etag);
    std::filesystem::remove_all(root);
}

TEST_CASE("production errors render the 500 view") {
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app.router().get("/boom", [](only::Request&) -> only::Response { throw std::runtime_error("hidden"); });
    only::Request request("GET", "/boom");
    const auto response = app.handle(request);
    REQUIRE(response.status() == 500);
    REQUIRE(response.body().find("Something went wrong") != std::string::npos);
    REQUIRE(response.body().find("hidden") == std::string::npos);
}
