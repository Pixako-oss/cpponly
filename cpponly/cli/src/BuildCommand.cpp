#include <filesystem>
#include <stdexcept>

#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Process.hpp"
#include "cpponly/cli/Project.hpp"

namespace only::cli {

std::string BuildCommand::name() const {
    return "build";
}

std::string BuildCommand::usage() const {
    return "build [--release]        Build assets, then configure and build with CMake";
}

int BuildCommand::run(const std::vector<std::string>& args, std::ostream& out) {
    const auto project = Project::find(std::filesystem::current_path());
    if (!project) {
        throw std::runtime_error("no cpponly project found here or in a parent directory");
    }
    const bool release = !args.empty() && args.front() == "--release";
    return build(project->root(), release ? "release" : "dev", out);
}

int BuildCommand::build(const std::filesystem::path& root, const std::string& preset, std::ostream& out) {
    std::vector<std::string> configure = {"cmake", "--preset", preset};
    if (std::filesystem::is_regular_file(std::filesystem::path(CPPONLY_SOURCE_ROOT) / "CMakeLists.txt")) {
        configure.push_back("-DCPPONLY_SOURCE_DIR=" + std::string(CPPONLY_SOURCE_ROOT));
    }
    AssetsCommand::build(root, out);
    out << "Configuring (" << preset << ")\n" << std::flush;
    if (const int code = Process::run(configure, root); code != 0) {
        return code;
    }
    out << "Building (" << preset << ")\n" << std::flush;
    return Process::run({"cmake", "--build", "--preset", preset}, root);
}

}
