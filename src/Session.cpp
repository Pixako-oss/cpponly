#include "cpponly/Session.hpp"

#include "cpponly/Random.hpp"

namespace only {

Session::Session(std::string id, std::unordered_map<std::string, std::string> values, bool fresh) : sessionId(std::move(id)), values(std::move(values)), fresh(fresh) {}

const std::string& Session::id() const {
    return sessionId;
}

std::optional<std::string> Session::get(const std::string& key) const {
    const auto found = values.find(key);
    if (found == values.end()) {
        return std::nullopt;
    }
    return found->second;
}

void Session::put(const std::string& key, std::string value) {
    values[key] = std::move(value);
    dirty = true;
}

void Session::forget(const std::string& key) {
    dirty = values.erase(key) > 0 || dirty;
}

const std::unordered_map<std::string, std::string>& Session::all() const {
    return values;
}

void Session::regenerate() {
    if (!oldId && !fresh) {
        oldId = sessionId;
    }
    sessionId = Random::token(32);
    dirty = true;
}

void Session::invalidate() {
    values.clear();
    incoming = nlohmann::json::object();
    regenerate();
}

const std::optional<std::string>& Session::previousId() const {
    return oldId;
}

bool Session::isDirty() const {
    return dirty;
}

bool Session::isFresh() const {
    return fresh;
}

void Session::flash(const std::string& key, nlohmann::json value) {
    auto next = nlohmann::json::object();
    if (const auto found = values.find("_flash"); found != values.end()) {
        next = nlohmann::json::parse(found->second, nullptr, false);
        if (!next.is_object()) {
            next = nlohmann::json::object();
        }
    }
    next[key] = std::move(value);
    put("_flash", next.dump());
}

nlohmann::json Session::flashed(const std::string& key) const {
    if (incoming.contains(key)) {
        return incoming.at(key);
    }
    return nullptr;
}

void Session::ageFlash() {
    const auto found = values.find("_flash");
    if (found == values.end()) {
        return;
    }
    incoming = nlohmann::json::parse(found->second, nullptr, false);
    if (!incoming.is_object()) {
        incoming = nlohmann::json::object();
    }
    values.erase(found);
    dirty = true;
}

std::optional<long long> Session::secondsLeft() const {
    return remaining;
}

void Session::setSecondsLeft(long long seconds) {
    remaining = seconds;
}

}
