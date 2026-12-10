#include "cpponly/DotEnv.hpp"

#include <fstream>
#include <sstream>

namespace only {

std::unordered_map<std::string, std::string> DotEnv::parse(std::string_view content) {
    std::unordered_map<std::string, std::string> values;
    std::istringstream stream{std::string(content)};
    std::string line;
    while (std::getline(stream, line)) {
        std::string entry = trim(line);
        if (entry.empty() || entry.front() == '#') {
            continue;
        }
        if (entry.rfind("export ", 0) == 0) {
            entry = trim(std::string_view(entry).substr(7));
        }
        const auto equals = entry.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        std::string key = trim(std::string_view(entry).substr(0, equals));
        if (!key.empty()) {
            values[key] = unquote(trim(std::string_view(entry).substr(equals + 1)));
        }
    }
    return values;
}

std::unordered_map<std::string, std::string> DotEnv::parseFile(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary);
    if (!input) {
        return {};
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return parse(buffer.str());
}

std::string DotEnv::trim(std::string_view value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return "";
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return std::string(value.substr(first, last - first + 1));
}

std::string DotEnv::unquote(std::string_view value) {
    if (value.size() >= 2 && (value.front() == '"' || value.front() == '\'') && value.back() == value.front()) {
        return std::string(value.substr(1, value.size() - 2));
    }
    const auto hash = value.find(" #");
    if (hash != std::string_view::npos) {
        return trim(value.substr(0, hash));
    }
    return std::string(value);
}

}
