#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include "cpponly/Config.hpp"
#include "cpponly/db/Connection.hpp"

namespace only::db {

class Database : public Executor {
public:
    using Factory = std::function<std::unique_ptr<Connection>()>;

    Database(Factory factory, std::size_t poolSize, std::chrono::milliseconds waitTimeout = std::chrono::seconds(10));

    static std::shared_ptr<Database> mysql(const Config& config);
    static void setDefault(std::shared_ptr<Database> database);
    static Database& instance();
    static bool hasDefault();

    Result run(const std::string& sql, const std::vector<Value>& params = {}) override;
    void transaction(const std::function<void(Executor&)>& work);
    std::size_t idleConnections();

private:
    class Lease {
    public:
        Lease(Database& owner, std::unique_ptr<Connection> connection);
        Lease(const Lease&) = delete;
        Lease& operator=(const Lease&) = delete;
        ~Lease();
        Connection& operator*();
        void discard();

    private:
        Database& owner;
        std::unique_ptr<Connection> connection;
        bool broken = false;
    };

    Lease acquire();
    void release(std::unique_ptr<Connection> connection);

    Factory factory;
    std::size_t poolSize;
    std::chrono::milliseconds waitTimeout;
    std::size_t open = 0;
    std::mutex mutex;
    std::condition_variable available;
    std::vector<std::unique_ptr<Connection>> idle;
};

}
