#include "cpponly/db/MySqlSessionStore.hpp"

#include <nlohmann/json.hpp>

namespace only::db {

MySqlSessionStore::MySqlSessionStore(std::shared_ptr<Database> database, std::chrono::seconds lifetime) : database(std::move(database)), lifetime(lifetime) {}

void MySqlSessionStore::createTable() {
    database->run("CREATE TABLE IF NOT EXISTS `cpponly_sessions` (`id` VARCHAR(128) NOT NULL PRIMARY KEY, `payload` MEDIUMTEXT NOT NULL, `expires_at` DATETIME NOT NULL, INDEX `cpponly_sessions_expires_at` (`expires_at`))");
}

std::unique_ptr<Session> MySqlSessionStore::load(const std::string& id) {
    const auto result = database->run("SELECT `payload`, TIMESTAMPDIFF(SECOND, UTC_TIMESTAMP(), `expires_at`) AS `remaining` FROM `cpponly_sessions` WHERE `id` = ? AND `expires_at` > UTC_TIMESTAMP()", {id});
    if (result.rows.empty()) {
        return nullptr;
    }
    const auto& row = result.rows.front();
    const auto payload = nlohmann::json::parse(Values::as<std::string>(row.at("payload")), nullptr, false);
    std::unordered_map<std::string, std::string> values;
    if (payload.is_object()) {
        for (const auto& [key, value] : payload.items()) {
            if (value.is_string()) {
                values[key] = value.get<std::string>();
            }
        }
    }
    auto session = std::make_unique<Session>(id, std::move(values));
    session->setSecondsLeft(Values::as<long long>(row.at("remaining")));
    return session;
}

void MySqlSessionStore::save(const Session& session) {
    nlohmann::json payload = session.all();
    database->run("INSERT INTO `cpponly_sessions` (`id`, `payload`, `expires_at`) VALUES (?, ?, DATE_ADD(UTC_TIMESTAMP(), INTERVAL ? SECOND)) ON DUPLICATE KEY UPDATE `payload` = VALUES(`payload`), `expires_at` = VALUES(`expires_at`)", {session.id(), payload.dump(), static_cast<std::int64_t>(lifetime.count())});
    if (++writes % 200 == 0) {
        database->run("DELETE FROM `cpponly_sessions` WHERE `expires_at` < UTC_TIMESTAMP()");
    }
}

void MySqlSessionStore::destroy(const std::string& id) {
    database->run("DELETE FROM `cpponly_sessions` WHERE `id` = ?", {id});
}

void MySqlSessionStore::touch(const Session& session) {
    const auto left = session.secondsLeft();
    if (left && *left > lifetime.count() / 2) {
        return;
    }
    database->run("UPDATE `cpponly_sessions` SET `expires_at` = DATE_ADD(UTC_TIMESTAMP(), INTERVAL ? SECOND) WHERE `id` = ?", {static_cast<std::int64_t>(lifetime.count()), session.id()});
}

}
