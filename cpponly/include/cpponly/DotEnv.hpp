#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

namespace only {

class DotEnv {
public:
    static std::unordered_map<std::string, std::string> parse(std::string_view content);
    static std::unordered_map<std::string, std::string> parseFile(const std::filesystem::path& file);

private:
    static std::string trim(std::string_view value);
    static std::string unquote(std::string_view value);
};

}
