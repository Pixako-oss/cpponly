#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace only::cli {

class Project {
public:
    explicit Project(std::filesystem::path root);

    static std::optional<Project> find(std::filesystem::path start);
    const std::filesystem::path& root() const;
    std::string name() const;
    std::filesystem::path binary(const std::string& preset) const;
    bool writeEnvIfMissing() const;
    static std::string newKey();

private:
    std::filesystem::path rootPath;
};

}
