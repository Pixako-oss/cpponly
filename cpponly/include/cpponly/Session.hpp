#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <unordered_map>

namespace only {

class Session {
public:
    Session(std::string id, std::unordered_map<std::string, std::string> values = {}, bool fresh = false);

    const std::string& id() const;
    std::optional<std::string> get(const std::string& key) const;
    void put(const std::string& key, std::string value);
    void forget(const std::string& key);
    const std::unordered_map<std::string, std::string>& all() const;

    void regenerate();
    void invalidate();
    const std::optional<std::string>& previousId() const;
    bool isDirty() const;
    bool isFresh() const;

    void flash(const std::string& key, nlohmann::json value);
    nlohmann::json flashed(const std::string& key) const;
    void ageFlash();

    std::optional<long long> secondsLeft() const;
    void setSecondsLeft(long long seconds);

private:
    std::string sessionId;
    std::unordered_map<std::string, std::string> values;
    std::optional<std::string> oldId;
    nlohmann::json incoming = nlohmann::json::object();
    std::optional<long long> remaining;
    bool fresh;
    bool dirty = false;
};

}
