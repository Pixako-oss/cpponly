#include "cpponly/Config.hpp"

#include <cstdlib>
#include <stdexcept>

#include "cpponly/Bytes.hpp"
#include "cpponly/DotEnv.hpp"
#include "cpponly/Log.hpp"

namespace only {

Config::Config(std::unordered_map<std::string, std::string> values, std::filesystem::path root) : values(std::move(values)), rootPath(std::filesystem::absolute(std::move(root)).lexically_normal()) {}

Config Config::load(const std::filesystem::path& root) {
    auto values = DotEnv::parseFile(root / ".env");
    for (const auto& [key, value] : values) {
        const char* environment = std::getenv(key.c_str());
        if (environment != nullptr && value != environment) {
            Log::warning(key + " is set in the environment, which overrides the value in .env");
        }
    }
    return Config(std::move(values), root);
}

Config Config::fromMap(std::unordered_map<std::string, std::string> values, std::filesystem::path root) {
    return Config(std::move(values), std::move(root));
}

std::optional<std::string> Config::find(const std::string& key) const {
    if (const char* environment = std::getenv(key.c_str())) {
        return std::string(environment);
    }
    const auto found = values.find(key);
    if (found == values.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::string Config::get(const std::string& key, const std::string& fallback) const {
    return find(key).value_or(fallback);
}

int Config::getInt(const std::string& key, int fallback) const {
    const auto value = find(key);
    if (!value) {
        return fallback;
    }
    try {
        return std::stoi(*value);
    } catch (const std::exception&) {
        throw std::runtime_error("Config key " + key + " must be an integer");
    }
}

std::uint64_t Config::getBytes(const std::string& key, std::uint64_t fallback) const {
    const auto value = find(key);
    if (!value || value->empty()) {
        return fallback;
    }
    try {
        return Bytes::parse(*value);
    } catch (const std::exception&) {
        throw std::runtime_error("Config key " + key + " must be a size like 1048576, 64M or 50G");
    }
}

bool Config::getBool(const std::string& key, bool fallback) const {
    const auto value = find(key);
    if (!value) {
        return fallback;
    }
    return *value == "1" || *value == "true" || *value == "yes" || *value == "on";
}

std::string Config::require(const std::string& key) const {
    const auto value = find(key);
    if (!value || value->empty()) {
        throw std::runtime_error("Missing required config key: " + key);
    }
    return *value;
}

const std::filesystem::path& Config::root() const {
    return rootPath;
}

bool Config::isProduction() const {
    return get("APP_ENV", "production") == "production";
}

}
