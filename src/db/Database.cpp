#include "cpponly/db/Database.hpp"

#include <stdexcept>

#include "cpponly/db/MySqlConnection.hpp"

namespace only::db {

namespace {

std::shared_ptr<Database>& defaultDatabase() {
    static std::shared_ptr<Database> database;
    return database;
}

}

Database::Database(Factory factory, std::size_t poolSize, std::chrono::milliseconds waitTimeout) : factory(std::move(factory)), poolSize(poolSize == 0 ? 1 : poolSize), waitTimeout(waitTimeout) {}

std::shared_ptr<Database> Database::mysql(const Config& config) {
    MySqlOptions options;
    options.host = config.get("DB_HOST", "127.0.0.1");
    options.port = static_cast<unsigned short>(config.getInt("DB_PORT", 3306));
    options.database = config.require("DB_DATABASE");
    options.username = config.require("DB_USERNAME");
    options.password = config.get("DB_PASSWORD", "");
    return std::make_shared<Database>([options] { return std::make_unique<MySqlConnection>(options); }, static_cast<std::size_t>(config.getInt("DB_POOL", 8)), std::chrono::seconds(config.getInt("DB_POOL_TIMEOUT", 10)));
}

void Database::setDefault(std::shared_ptr<Database> database) {
    defaultDatabase() = std::move(database);
}

Database& Database::instance() {
    if (!defaultDatabase()) {
        throw std::logic_error("No default database; call only::db::Database::setDefault first");
    }
    return *defaultDatabase();
}

bool Database::hasDefault() {
    return defaultDatabase() != nullptr;
}

Result Database::run(const std::string& sql, const std::vector<Value>& params) {
    auto lease = acquire();
    try {
        return (*lease).run(sql, params);
    } catch (...) {
        if (!(*lease).healthy()) {
            lease.discard();
        }
        throw;
    }
}

void Database::transaction(const std::function<void(Executor&)>& work) {
    auto lease = acquire();
    Connection& connection = *lease;
    connection.run("START TRANSACTION");
    try {
        work(connection);
        connection.run("COMMIT");
    } catch (...) {
        try {
            connection.run("ROLLBACK");
        } catch (...) {
            lease.discard();
        }
        throw;
    }
}

std::size_t Database::idleConnections() {
    std::lock_guard lock(mutex);
    return idle.size();
}

Database::Lease Database::acquire() {
    std::unique_lock lock(mutex);
    if (!available.wait_for(lock, waitTimeout, [this] { return !idle.empty() || open < poolSize; })) {
        throw std::runtime_error("No database connection became free within the pool timeout");
    }
    if (!idle.empty()) {
        auto connection = std::move(idle.back());
        idle.pop_back();
        return Lease(*this, std::move(connection));
    }
    ++open;
    lock.unlock();
    try {
        return Lease(*this, factory());
    } catch (...) {
        lock.lock();
        --open;
        available.notify_one();
        throw;
    }
}

void Database::release(std::unique_ptr<Connection> connection) {
    std::lock_guard lock(mutex);
    if (connection) {
        idle.push_back(std::move(connection));
    } else {
        --open;
    }
    available.notify_one();
}

Database::Lease::Lease(Database& owner, std::unique_ptr<Connection> connection) : owner(owner), connection(std::move(connection)) {}

Database::Lease::~Lease() {
    owner.release(broken ? nullptr : std::move(connection));
}

Connection& Database::Lease::operator*() {
    return *connection;
}

void Database::Lease::discard() {
    broken = true;
}

}
