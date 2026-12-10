#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "cpponly/db/Query.hpp"

using only::db::Query;
using only::db::Value;

TEST_CASE("queries quote identifiers and bind every value") {
    const auto [sql, params] = Query("users").where("email", "user@example.com").where("age", ">=", Value(std::int64_t{18})).orderBy("id", "desc").limit(10).offset(20).toSelect();
    REQUIRE(sql == "SELECT * FROM `users` WHERE `email` = ? AND `age` >= ? ORDER BY `id` DESC LIMIT 10 OFFSET 20");
    REQUIRE(params.size() == 2);
    REQUIRE(std::get<std::string>(params.at(0)) == "user@example.com");
}

TEST_CASE("hostile input stays a parameter") {
    const auto [sql, params] = Query("users").where("name", "x' OR '1'='1").toSelect();
    REQUIRE(sql.find("OR '1'") == std::string::npos);
    REQUIRE(std::get<std::string>(params.at(0)) == "x' OR '1'='1");
}

TEST_CASE("invalid identifiers, operators and directions are refused") {
    REQUIRE_THROWS_AS(Query("users; DROP TABLE users"), std::invalid_argument);
    REQUIRE_THROWS_AS(Query("users").where("name`", "x"), std::invalid_argument);
    REQUIRE_THROWS_AS(Query("users").where("name", "= 1 OR", "x"), std::invalid_argument);
    REQUIRE_THROWS_AS(Query("users").orderBy("id", "desc; drop"), std::invalid_argument);
}

TEST_CASE("whereIn, whereNull, orWhere and select build correct SQL") {
    const auto [sql, params] = Query("posts").select({"id", "title"}).whereIn("id", {Value(std::int64_t{1}), Value(std::int64_t{2})}).orWhere("title", "like", "%c++%").whereNull("deleted_at").toSelect();
    REQUIRE(sql == "SELECT `id`, `title` FROM `posts` WHERE `id` IN (?, ?) OR `title` LIKE ? AND `deleted_at` IS NULL");
    REQUIRE(params.size() == 3);
    const auto [empty, none] = Query("posts").whereIn("id", {}).toSelect();
    REQUIRE(empty == "SELECT * FROM `posts` WHERE 1 = 0");
}

TEST_CASE("insert, update, delete and count statements") {
    REQUIRE(Query("users").toInsert({{"name", "Ada"}}).first == "INSERT INTO `users` (`name`) VALUES (?)");
    const auto [update, updateParams] = Query("users").where("id", Value(std::int64_t{3})).toUpdate({{"name", "Grace"}});
    REQUIRE(update == "UPDATE `users` SET `name` = ? WHERE `id` = ?");
    REQUIRE(updateParams.size() == 2);
    REQUIRE(Query("users").where("id", Value(std::int64_t{3})).toDelete().first == "DELETE FROM `users` WHERE `id` = ?");
    REQUIRE(Query("users").toCount().first == "SELECT COUNT(*) AS `aggregate` FROM `users`");
}
