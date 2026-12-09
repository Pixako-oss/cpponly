#include "cpponly/MemorySessionStore.hpp"

namespace only {

MemorySessionStore::MemorySessionStore(std::chrono::seconds lifetime) : lifetime(lifetime) {}

std::unique_ptr<Session> MemorySessionStore::load(const std::string& id) {
    std::lock_guard lock(mutex);
    const auto found = sessions.find(id);
    if (found == sessions.end()) {
        return nullptr;
    }
    if (found->second.expires <= std::chrono::steady_clock::now()) {
        sessions.erase(found);
        return nullptr;
    }
    return std::make_unique<Session>(id, found->second.values);
}

void MemorySessionStore::save(const Session& session) {
    const auto now = std::chrono::steady_clock::now();
    std::lock_guard lock(mutex);
    sessions[session.id()] = Entry{session.all(), now + lifetime};
    if (++writes % 256 == 0) {
        purgeExpired(now);
    }
}

void MemorySessionStore::destroy(const std::string& id) {
    std::lock_guard lock(mutex);
    sessions.erase(id);
}

void MemorySessionStore::touch(const Session& session) {
    std::lock_guard lock(mutex);
    if (const auto found = sessions.find(session.id()); found != sessions.end()) {
        found->second.expires = std::chrono::steady_clock::now() + lifetime;
    }
}

std::size_t MemorySessionStore::size() {
    std::lock_guard lock(mutex);
    purgeExpired(std::chrono::steady_clock::now());
    return sessions.size();
}

void MemorySessionStore::purgeExpired(std::chrono::steady_clock::time_point now) {
    std::erase_if(sessions, [now](const auto& entry) { return entry.second.expires <= now; });
}

}
