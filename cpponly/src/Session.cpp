#include "cpponly/Session.hpp"

namespace only {

Session::Session(std::string id, std::unordered_map<std::string, std::string> values) : sessionId(std::move(id)), values(std::move(values)) {}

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
}

void Session::forget(const std::string& key) {
    values.erase(key);
}

const std::unordered_map<std::string, std::string>& Session::all() const {
    return values;
}

}
