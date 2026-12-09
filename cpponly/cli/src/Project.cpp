#include "cpponly/cli/Project.hpp"

#include <cpponly/Random.hpp>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace only::cli {

namespace {

std::string readFile(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

}

Project::Project(std::filesystem::path root) : rootPath(std::filesystem::absolute(std::move(root)).lexically_normal()) {}

std::optional<Project> Project::find(std::filesystem::path start) {
    auto current = std::filesystem::absolute(std::move(start)).lexically_normal();
    for (;;) {
        const auto lists = current / "CMakeLists.txt";
        if (std::filesystem::is_regular_file(lists) && readFile(lists).find("cpponly::cpponly") != std::string::npos) {
            return Project(current);
        }
        if (current == current.root_path()) {
            return std::nullopt;
        }
        current = current.parent_path();
    }
}

const std::filesystem::path& Project::root() const {
    return rootPath;
}

std::string Project::name() const {
    static const std::regex pattern("project\\(\\s*([A-Za-z0-9_-]+)");
    const auto content = readFile(rootPath / "CMakeLists.txt");
    std::smatch match;
    if (!std::regex_search(content, match, pattern)) {
        throw std::runtime_error("No project() found in " + (rootPath / "CMakeLists.txt").string());
    }
    return match[1].str();
}

std::filesystem::path Project::binary(const std::string& preset) const {
    return rootPath / "build" / preset / name();
}

bool Project::writeEnvIfMissing() const {
    const auto env = rootPath / ".env";
    const auto example = rootPath / ".env.example";
    if (std::filesystem::exists(env) || !std::filesystem::is_regular_file(example)) {
        return false;
    }
    std::istringstream lines(readFile(example));
    std::ofstream output(env, std::ios::binary);
    std::string line;
    while (std::getline(lines, line)) {
        output << (line == "APP_KEY=" ? "APP_KEY=" + newKey() : line) << "\n";
    }
    std::filesystem::permissions(env, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
    return true;
}

std::string Project::newKey() {
    return only::Random::token(32);
}

}
