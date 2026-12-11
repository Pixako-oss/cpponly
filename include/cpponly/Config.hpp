#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>

namespace only {

class Config {
public:
    static Config load(const std::filesystem::path& root);
    static Config fromMap(std::unordered_map<std::string, std::string> values, std::filesystem::path root = std::filesystem::current_path());

    std::optional<std::string> find(const std::string& key) const;
    std::string get(const std::string& key, const std::string& fallback = "") const;
    int getInt(const std::string& key, int fallback) const;
    std::uint64_t getBytes(const std::string& key, std::uint64_t fallback) const;
    bool getBool(const std::string& key, bool fallback) const;
    std::string require(const std::string& key) const;
    const std::filesystem::path& root() const;
    bool isProduction() const;

private:
    Config(std::unordered_map<std::string, std::string> values, std::filesystem::path root);

    std::unordered_map<std::string, std::string> values;
    std::filesystem::path rootPath;
};

}
