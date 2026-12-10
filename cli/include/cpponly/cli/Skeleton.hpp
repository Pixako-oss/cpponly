#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace only::cli {

class Skeleton {
public:
    static std::optional<std::filesystem::path> locate();
    static void create(const std::filesystem::path& source, const std::filesystem::path& target, const std::string& name);

private:
    static bool skip(const std::filesystem::path& relative);
    static void rename(const std::filesystem::path& cmakeLists, const std::string& name);
    static void renameManifest(const std::filesystem::path& manifest, const std::string& name);
};

}
