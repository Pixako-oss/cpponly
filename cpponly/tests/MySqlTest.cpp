#include <catch2/catch_test_macros.hpp>
#include <cstdlib>

#include "cpponly/Config.hpp"
#include "cpponly/db/Database.hpp"
#include "cpponly/db/Model.hpp"

namespace {

class Note : public only::db::Model<Note> {
public:
    static constexpr std::string_view table = "cpponly_test_notes";
    static inline const std::vector<std::string> fillable = {"title"};
    static constexpr bool timestamps = true;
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
