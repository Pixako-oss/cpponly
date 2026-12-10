#include "cpponly/cli/Skeleton.hpp"

#include <cstdlib>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace only::cli {

std::optional<std::filesystem::path> Skeleton::locate() {
    std::vector<std::filesystem::path> candidates;
    if (const char* fromEnvironment = std::getenv("CPPONLY_SKELETON")) {
        candidates.emplace_back(fromEnvironment);
    }
    candidates.emplace_back(CPPONLY_SKELETON_SOURCE);
    candidates.emplace_back(CPPONLY_SKELETON_INSTALLED);
    for (const auto& candidate : candidates) {
        if (std::filesystem::is_regular_file(candidate / "CMakeLists.txt")) {
            return candidate;
        }
    }
    return std::nullopt;
}

void Skeleton::create(const std::filesystem::path& source, const std::filesystem::path& target, const std::string& name) {
    if (std::filesystem::exists(target) && !std::filesystem::is_empty(target)) {
        throw std::runtime_error(target.string() + " already exists and is not empty");
    }
    std::filesystem::create_directories(target);
    for (auto entry = std::filesystem::recursive_directory_iterator(source); entry != std::filesystem::recursive_directory_iterator(); ++entry) {
        const auto relative = entry->path().lexically_relative(source);
        if (skip(relative)) {
            if (entry->is_directory()) {
                entry.disable_recursion_pending();
            }
            continue;
        }
        if (entry->is_directory()) {
            std::filesystem::create_directories(target / relative);
        } else if (entry->is_regular_file()) {
            std::filesystem::copy_file(entry->path(), target / relative);
        }
    }
    rename(target / "CMakeLists.txt", name);
    renameManifest(target / "vcpkg.json", name);
}

bool Skeleton::skip(const std::filesystem::path& relative) {
    const auto first = relative.begin()->string();
    return first == "build" || first == ".env" || first == "README.md" || first == "Dockerfile";
}

void Skeleton::renameManifest(const std::filesystem::path& manifest, const std::string& name) {
    if (!std::filesystem::is_regular_file(manifest)) {
        return;
    }
    std::ifstream input(manifest);
    auto document = nlohmann::json::parse(input);
    input.close();
    document["name"] = name;
    std::ofstream output(manifest, std::ios::trunc);
    output << document.dump(2) << "\n";
}

void Skeleton::rename(const std::filesystem::path& cmakeLists, const std::string& name) {
    std::ifstream input(cmakeLists, std::ios::binary);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    input.close();
    std::string content = buffer.str();
    const std::string from = "project(website ";
    const auto position = content.find(from);
    if (position == std::string::npos) {
        throw std::runtime_error("Skeleton CMakeLists.txt has no project(website ...)");
    }
    content.replace(position, from.size(), "project(" + name + " ");
    std::ofstream output(cmakeLists, std::ios::binary | std::ios::trunc);
    output << content;
}

}
