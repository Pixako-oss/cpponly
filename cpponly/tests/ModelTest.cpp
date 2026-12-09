#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <vector>

#include "cpponly/App.hpp"
#include "cpponly/HttpError.hpp"
#include "cpponly/db/Model.hpp"

namespace {

class FakeExecutor : public only::db::Executor {
public:
    only::db::Result run(const std::string& sql, const std::vector<only::db::Value>& params) override {
        calls.push_back({sql, params});
        only::db::Result result;
        result.rows = rows;
        result.affectedRows = 1;
        result.lastInsertId = 42;
        return result;
    }

    std::vector<std::pair<std::string, std::vector<only::db::Value>>> calls;
    std::vector<only::db::Row> rows;
};

class User : public only::db::Model<User> {
public:
    static constexpr std::string_view table = "users";
    static inline const std::vector<std::string> fillable = {"name", "email"};
    static inline const std::vector<std::string> hidden = {"password_hash"};
    static constexpr bool timestamps = true;

    std::string name() const {
        return get<std::string>("name");
    }
};

class Tag : public only::db::Model<Tag> {
public:
    static constexpr std::string_view table = "tags";
    static constexpr std::string_view primaryKey = "slug";
};

}

TEST_CASE("find runs a bound select and maps the row") {
    FakeExecutor db;
    db.rows = {{{"id", std::int64_t{1}}, {"name", "Ada"}, {"password_hash", "secret"}}};
    const auto user = User::find(std::int64_t{1}, db);
    REQUIRE(user.has_value());
    REQUIRE(user->name() == "Ada");
    REQUIRE(user->exists());
    REQUIRE(db.calls.at(0).first == "SELECT * FROM `users` WHERE `id` = ? LIMIT 1");
    REQUIRE(user->toJson().contains("name"));
    REQUIRE_FALSE(user->toJson().contains("password_hash"));
}

TEST_CASE("findOrFail turns a missing row into a 404") {
    FakeExecutor db;
    try {
        User::findOrFail(std::int64_t{9}, db);
        FAIL("expected HttpError");
    } catch (const only::HttpError& error) {
        REQUIRE(error.status() == 404);
    }
}

TEST_CASE("save inserts new models with timestamps and stores the new id") {
    FakeExecutor db;
    User user;
    user.set("name", "Grace").save(db);
    REQUIRE(user.exists());
    REQUIRE(user.get<std::int64_t>("id") == 42);
    const auto& [sql, params] = db.calls.at(0);
    REQUIRE(sql.rfind("INSERT INTO `users`", 0) == 0);
    REQUIRE(sql.find("`created_at`") != std::string::npos);
    REQUIRE(sql.find("`updated_at`") != std::string::npos);
    REQUIRE(params.size() == 3);
}

TEST_CASE("save updates only changed columns of existing models") {
    FakeExecutor db;
    auto user = User::fromDatabase({{"id", std::int64_t{5}}, {"name", "Ada"}, {"email", "a@example.com"}});
    user.save(db);
    REQUIRE(db.calls.empty());
    user.set("email", "ada@example.com").save(db);
    REQUIRE(db.calls.at(0).first.rfind("UPDATE `users` SET", 0) == 0);
    REQUIRE(db.calls.at(0).first.find("`name`") == std::string::npos);
    REQUIRE(db.calls.at(0).first.find("WHERE `id` = ?") != std::string::npos);
}

TEST_CASE("fill only takes fillable columns from the request") {
    only::Request request("POST", "/users");
    request.setHeader("Content-Type", "application/x-www-form-urlencoded");
    request.setBody("name=Ada&email=a%40example.com&is_admin=1");
    User user;
    user.fill(request);
    REQUIRE(user.get<std::string>("email") == "a@example.com");
    REQUIRE(only::db::Values::isNull(user["is_admin"]));
}

TEST_CASE("query chains and custom primary keys") {
    FakeExecutor db;
    User::where("name", "like", "A%", db).orderBy("id").limit(5).get();
    REQUIRE(db.calls.at(0).first == "SELECT * FROM `users` WHERE `name` LIKE ? ORDER BY `id` ASC LIMIT 5");
    Tag::find("cpp", db);
    REQUIRE(db.calls.at(1).first == "SELECT * FROM `tags` WHERE `slug` = ? LIMIT 1");
    auto tag = Tag::fromDatabase({{"slug", "cpp"}});
    tag.remove(db);
    REQUIRE(db.calls.at(2).first == "DELETE FROM `tags` WHERE `slug` = ?");
}

TEST_CASE("an HttpError 404 thrown in a controller renders the 404 page") {
    only::App app(only::Config::fromMap({{"APP_ENV", "production"}}, CPPONLY_FIXTURES));
    app.router().get("/users/{id}", [](only::Request&) -> only::Response { throw only::HttpError(404, "missing"); });
    only::Request request("GET", "/users/7");
    const auto response = app.handle(request);
    REQUIRE(response.status() == 404);
    REQUIRE(response.body().find("<h1>404</h1>") != std::string::npos);
}

TEST_CASE("the service container builds singletons lazily") {
    struct Mailer {
        int sent = 0;
    };
    struct Signup {
        explicit Signup(std::shared_ptr<Mailer> mailer) : mailer(std::move(mailer)) {}
        std::shared_ptr<Mailer> mailer;
    };
    only::Container container;
    container.singleton<Mailer>([](only::Container&) { return std::make_shared<Mailer>(); });
    container.singleton<Signup>([](only::Container& c) { return std::make_shared<Signup>(c.get<Mailer>()); });
    REQUIRE(container.get<Signup>()->mailer == container.get<Mailer>());
    REQUIRE(container.get<Signup>() == container.get<Signup>());
    REQUIRE_THROWS(container.get<std::string>());
}
