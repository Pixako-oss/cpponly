#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <memory>

#include "cpponly/App.hpp"
#include "cpponly/CsrfMiddleware.hpp"
#include "cpponly/MemorySessionStore.hpp"
#include "cpponly/Multipart.hpp"
#include "cpponly/SessionMiddleware.hpp"
#include "cpponly/Validator.hpp"

namespace {

std::string cookieOf(const only::Response& response, const std::string& fallback) {
    const auto header = response.findHeader("set-cookie");
    return header ? header->substr(0, header->find(';')) : fallback;
}

std::unique_ptr<only::App> makeApp() {
    auto app = std::make_unique<only::App>(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app->use(std::make_shared<only::SessionMiddleware>(std::make_shared<only::MemorySessionStore>(), only::Signer(std::string(32, 'k')), false));
    app->router().get("/form", [&view = app->view()](only::Request& request) { return view.render(request, "form"); });
    app->router().post("/form", [](only::Request& request) { const auto data = request.validate({{"email", "required|email"}, {"password", "required|min:8"}}); request.session()->flash("status", "Saved " + data["email"].get<std::string>()); return only::Response::redirect("/form", 303); });
    return app;
}

}

TEST_CASE("validator rules report readable errors per field") {
    const auto input = nlohmann::json{{"email", "nope"}, {"age", "x"}, {"name", ""}, {"password", "secret123"}, {"password_confirmation", "other"}, {"role", "root"}, {"slug", "a b"}};
    const auto errors = only::Validator::errors(input, {{"email", "required|email"}, {"age", "integer"}, {"name", "required"}, {"password", "confirmed|min:8"}, {"role", "in:admin,user"}, {"slug", "alpha_dash|max:3"}, {"missing", "max:3"}});
    REQUIRE(errors.contains("email"));
    REQUIRE(errors.contains("age"));
    REQUIRE(errors.contains("name"));
    REQUIRE(errors.contains("password"));
    REQUIRE(errors.contains("role"));
    REQUIRE(errors["slug"].size() == 1);
    REQUIRE_FALSE(errors.contains("missing"));
    REQUIRE(only::Validator::errors({{"email", "ada@example.com"}, {"n", "12"}}, {{"email", "email"}, {"n", "integer|min:10|max:20"}}).empty());
}

TEST_CASE("validation failures redirect back with errors and old input, but never passwords") {
    auto app = makeApp();
    only::Request post("POST", "/form");
    post.setHeader("Content-Type", "application/x-www-form-urlencoded");
    post.setHeader("Referer", "http://localhost/form");
    post.setHeader("Host", "localhost");
    post.setBody("email=ada%40bad&password=short");
    const auto failed = app->handle(post);
    REQUIRE(failed.status() == 303);
    REQUIRE(failed.findHeader("location") == "/form");
    const auto cookie = cookieOf(failed, "");
    only::Request back("GET", "/form");
    back.setHeader("Cookie", cookie);
    const auto page = app->handle(back);
    REQUIRE(page.body().find("class=\"error\"") != std::string::npos);
    REQUIRE(page.body().find("value=\"ada@bad\"") != std::string::npos);
    REQUIRE(page.body().find("short") == std::string::npos);
    only::Request again("GET", "/form");
    again.setHeader("Cookie", cookieOf(page, cookie));
    REQUIRE(app->handle(again).body().find("class=\"error\"") == std::string::npos);
}

TEST_CASE("flash messages survive exactly one redirect") {
    auto app = makeApp();
    only::Request post("POST", "/form");
    post.setHeader("Content-Type", "application/x-www-form-urlencoded");
    post.setBody("email=ada%40example.com&password=longenough");
    const auto saved = app->handle(post);
    REQUIRE(saved.status() == 303);
    const auto cookie = cookieOf(saved, "");
    only::Request first("GET", "/form");
    first.setHeader("Cookie", cookie);
    const auto shown = app->handle(first);
    REQUIRE(shown.body().find("Saved ada@example.com") != std::string::npos);
    only::Request second("GET", "/form");
    second.setHeader("Cookie", cookieOf(shown, cookie));
    REQUIRE(app->handle(second).body().find("Saved") == std::string::npos);
}

TEST_CASE("json clients get validation errors as 422 json") {
    auto app = makeApp();
    only::Request post("POST", "/form");
    post.setHeader("Content-Type", "application/json");
    post.setBody(R"({"email":"bad"})");
    const auto response = app->handle(post);
    REQUIRE(response.status() == 422);
    const auto body = nlohmann::json::parse(response.body());
    REQUIRE(body["errors"].contains("email"));
    REQUIRE(body["errors"].contains("password"));
}

TEST_CASE("multipart bodies yield fields and uploaded files") {
    using namespace std::string_literals;
    const auto body = "--XyZ\r\nContent-Disposition: form-data; name=\"title\"\r\n\r\nHello\r\n--XyZ\r\nContent-Disposition: form-data; name=\"avatar\"; filename=\"me.PNG\"\r\nContent-Type: image/png\r\n\r\n\x89PNG\r\n\x00" "data\r\n--XyZ--\r\n"s;
    REQUIRE(only::Multipart::boundary("multipart/form-data; boundary=XyZ") == "XyZ");
    REQUIRE(only::Multipart::boundary("multipart/form-data; boundary=\"XyZ\"") == "XyZ");
    only::Request request("POST", "/upload");
    request.setHeader("Content-Type", "multipart/form-data; boundary=XyZ");
    request.setBody(body);
    REQUIRE(request.input("title") == "Hello");
    const auto file = request.file("avatar");
    REQUIRE(file.has_value());
    REQUIRE(file->filename() == "me.PNG");
    REQUIRE(file->contentType() == "image/png");
    REQUIRE(file->extension() == "png");
    REQUIRE(file->size() == 11);
    const auto directory = std::filesystem::temp_directory_path() / "cpponly-upload-test";
    std::filesystem::remove_all(directory);
    const auto stored = file->store(directory);
    REQUIRE(stored.parent_path() == directory);
    REQUIRE(stored.filename().string().find("me") == std::string::npos);
    REQUIRE(std::filesystem::file_size(stored) == 11);
    std::filesystem::remove_all(directory);
}

TEST_CASE("multipart parsing tolerates broken bodies") {
    REQUIRE(only::Multipart::parse("garbage", "XyZ").fields.empty());
    REQUIRE(only::Multipart::parse("--XyZ\r\nContent-Disposition: form-data; name=\"a\"\r\n\r\nunterminated", "XyZ").fields.empty());
    REQUIRE_FALSE(only::Multipart::boundary("text/plain").has_value());
}
