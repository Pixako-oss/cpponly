#pragma once

#include <optional>
#include <string>
#include <unordered_map>

namespace only {

class Session {
public:
    Session(std::string id, std::unordered_map<std::string, std::string> values = {});

    const std::string& id() const;
    std::optional<std::string> get(const std::string& key) const;
    void put(const std::string& key, std::string value);
    void forget(const std::string& key);
    const std::unordered_map<std::string, std::string>& all() const;

private:
    std::string sessionId;
    std::unordered_map<std::string, std::string> values;
};

}
