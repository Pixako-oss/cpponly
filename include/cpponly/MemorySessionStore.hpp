#pragma once

#include <chrono>
#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>

#include "cpponly/SessionStore.hpp"

namespace only {

class MemorySessionStore : public SessionStore {
public:
    explicit MemorySessionStore(std::chrono::seconds lifetime = std::chrono::hours(2));
    MemorySessionStore(const MemorySessionStore&) = delete;
    MemorySessionStore& operator=(const MemorySessionStore&) = delete;

    std::unique_ptr<Session> load(const std::string& id) override;
    void save(const Session& session) override;
    void destroy(const std::string& id) override;
    void touch(const Session& session) override;
    std::size_t size();

private:
    struct Entry {
        std::unordered_map<std::string, std::string> values;
        std::chrono::steady_clock::time_point expires;
    };

    void purgeExpired(std::chrono::steady_clock::time_point now);

    std::chrono::seconds lifetime;
    std::mutex mutex;
    std::unordered_map<std::string, Entry> sessions;
    std::size_t writes = 0;
};

}
