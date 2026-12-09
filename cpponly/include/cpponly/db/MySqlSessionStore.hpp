#pragma once

#include <atomic>
#include <chrono>
#include <memory>

#include "cpponly/SessionStore.hpp"
#include "cpponly/db/Database.hpp"

namespace only::db {

class MySqlSessionStore : public SessionStore {
public:
    MySqlSessionStore(std::shared_ptr<Database> database, std::chrono::seconds lifetime = std::chrono::hours(2));

    void createTable();
    std::unique_ptr<Session> load(const std::string& id) override;
    void save(const Session& session) override;
    void destroy(const std::string& id) override;
    void touch(const Session& session) override;

private:
    std::shared_ptr<Database> database;
    std::chrono::seconds lifetime;
    std::atomic<std::size_t> writes = 0;
};

}
