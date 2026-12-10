#include <catch2/catch_test_macros.hpp>
#include <cstdlib>

#include "cpponly/Config.hpp"
#include "cpponly/db/Database.hpp"
#include "cpponly/db/Model.hpp"
#include "cpponly/db/MySqlConnection.hpp"
#include "cpponly/db/MySqlSessionStore.hpp"

namespace {

class Note : public only::db::Model<Note> {
public:
    static constexpr std::string_view table = "cpponly_test_notes";
    static inline const std::vector<std::string> fillable = {"title"};
    static constexpr bool timestamps = true;
};

class Author : public only::db::Model<Author> {
public:
    static constexpr std::string_view table = "cpponly_test_authors";
};

class Post : public only::db::Model<Post> {
public:
    static constexpr std::string_view table = "cpponly_test_posts";

    std::optional<Author> author() const {
        return belongsTo<Author>("author_id");
    }
};

bool enabled() {
    return std::getenv("DB_DATABASE") != nullptr && std::getenv("CPPONLY_TEST_MYSQL") != nullptr;
}

}

TEST_CASE("models round-trip through a real MySQL or MariaDB server", "[mysql]") {
    if (!enabled()) {
        SKIP("Set CPPONLY_TEST_MYSQL=1 and DB_* to run against a database");
    }
    auto db = only::db::Database::mysql(only::Config::fromMap({}));
    db->run("DROP TABLE IF EXISTS cpponly_test_notes");
    db->run("CREATE TABLE cpponly_test_notes (id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, title VARCHAR(200) NOT NULL, score DOUBLE NULL, created_at DATETIME NULL, updated_at DATETIME NULL)");
    only::db::Database::setDefault(db);

    auto note = Note::create({{"title", "first"}, {"score", 1.5}});
    REQUIRE(note.get<std::int64_t>("id") > 0);
    Note::create({{"title", "x' OR '1'='1"}});

    const auto found = Note::findOrFail(note.key());
    REQUIRE(found.get<std::string>("title") == "first");
    REQUIRE(found.get<double>("score") == 1.5);
    REQUIRE(found.get<std::string>("created_at").size() == 19);

    REQUIRE(Note::where("title", "x' OR '1'='1").count() == 1);
    REQUIRE(Note::where("title", "nope' OR '1'='1").count() == 0);

    auto edited = found;
    edited.set("title", "edited").save();
    REQUIRE(Note::find(note.key())->get<std::string>("title") == "edited");

    REQUIRE_THROWS(db->transaction([](only::db::Executor& tx) { Note::create({{"title", "rolled back"}}, tx); throw std::runtime_error("abort"); }));
    REQUIRE(Note::where("title", "rolled back").count() == 0);
    db->transaction([](only::db::Executor& tx) { Note::create({{"title", "committed"}}, tx); });
    REQUIRE(Note::where("title", "committed").count() == 1);

    REQUIRE(Note::all().size() == 3);
    edited.remove();
    REQUIRE_FALSE(Note::find(note.key()).has_value());
    REQUIRE(db->idleConnections() >= 1);
    db->run("DROP TABLE cpponly_test_notes");
    only::db::Database::setDefault(nullptr);
}

TEST_CASE("models follow relations and paginate", "[mysql]") {
    if (!enabled()) {
        SKIP("Set CPPONLY_TEST_MYSQL=1 and DB_* to run against a database");
    }
    auto db = only::db::Database::mysql(only::Config::fromMap({}));
    db->run("DROP TABLE IF EXISTS cpponly_test_posts");
    db->run("DROP TABLE IF EXISTS cpponly_test_authors");
    db->run("CREATE TABLE cpponly_test_authors (id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, name VARCHAR(100) NOT NULL)");
    db->run("CREATE TABLE cpponly_test_posts (id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, author_id BIGINT UNSIGNED NULL, title VARCHAR(100) NOT NULL)");
    only::db::Database::setDefault(db);
    const auto ada = Author::create({{"name", "Ada"}});
    const auto bob = Author::create({{"name", "Bob"}});
    for (int i = 0; i < 23; ++i) {
        Post::create({{"author_id", ada.key()}, {"title", "post " + std::to_string(i)}});
    }
    Post::create({{"author_id", bob.key()}, {"title", "bob's"}});
    const auto orphan = Post::create({{"title", "orphan"}});

    REQUIRE(ada.hasMany<Post>("author_id").count() == 23);
    REQUIRE(bob.hasOne<Post>("author_id")->get<std::string>("title") == "bob's");
    REQUIRE(Post::where("title", "bob's").firstOrFail().author()->get<std::string>("name") == "Bob");
    REQUIRE_FALSE(orphan.author().has_value());

    const auto page = ada.hasMany<Post>("author_id").orderBy("id").paginate(3, 10);
    REQUIRE(page.total == 23);
    REQUIRE(page.lastPage() == 3);
    REQUIRE(page.items.size() == 3);
    REQUIRE(page.items.front().get<std::string>("title") == "post 20");
    REQUIRE_FALSE(page.hasMore());
    REQUIRE(page.toJson()["prev_page"] == 2);
    REQUIRE(Post::query().paginate(99, 10).page == 3);
    REQUIRE(Post::query().paginate(-5, 10).page == 1);
    only::Request request("GET", "/?page=2");
    REQUIRE(Post::query().orderBy("id").paginate(request, 10).items.front().get<std::string>("title") == "post 10");

    for (int i = 0; i < 300; ++i) {
        db->run("SELECT ? AS n, " + std::to_string(i) + " AS k", {static_cast<std::int64_t>(i)});
    }
    REQUIRE_THROWS(db->run("SELECT * FROM cpponly_missing_table WHERE id = ?", {static_cast<std::int64_t>(1)}));
    REQUIRE(db->run("SELECT ? AS n", {static_cast<std::int64_t>(5)}).rows.front().at("n") == only::db::Value(static_cast<std::int64_t>(5)));

    db->run("DROP TABLE cpponly_test_posts");
    db->run("DROP TABLE cpponly_test_authors");
    only::db::Database::setDefault(nullptr);
}

TEST_CASE("sessions persist in MySQL across store instances", "[mysql]") {
    if (!enabled()) {
        SKIP("Set CPPONLY_TEST_MYSQL=1 and DB_* to run against a database");
    }
    auto db = only::db::Database::mysql(only::Config::fromMap({}));
    db->run("DROP TABLE IF EXISTS cpponly_sessions");
    only::db::MySqlSessionStore store(db, std::chrono::seconds(3600));
    store.createTable();
    only::Session session("abc", {}, true);
    session.put("user", "7");
    session.flash("status", "hi");
    store.save(session);
    only::db::MySqlSessionStore other(db, std::chrono::seconds(3600));
    auto loaded = other.load("abc");
    REQUIRE(loaded);
    REQUIRE(loaded->get("user") == "7");
    REQUIRE(*loaded->secondsLeft() > 3500);
    loaded->ageFlash();
    REQUIRE(loaded->flashed("status") == "hi");
    other.destroy("abc");
    REQUIRE_FALSE(other.load("abc"));
    only::Session expired("old", {{"k", "v"}}, true);
    only::db::MySqlSessionStore shortLived(db, std::chrono::seconds(0));
    shortLived.save(expired);
    REQUIRE_FALSE(store.load("old"));
    db->run("DROP TABLE cpponly_sessions");
}

TEST_CASE("failed MySQL logins say who connected where") {
    only::db::MySqlOptions options;
    options.host = "127.0.0.1";
    options.port = 1;
    options.database = "acs";
    options.username = "root";
    try {
        only::db::MySqlConnection connection(options);
        FAIL("connecting to a closed port must fail");
    } catch (const std::runtime_error& error) {
        const std::string message = error.what();
        REQUIRE(message.find("root to 127.0.0.1:1, database acs, with an empty password") != std::string::npos);
    }
}
