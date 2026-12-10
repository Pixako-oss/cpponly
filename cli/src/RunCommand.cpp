#include <filesystem>
#include <stdexcept>

#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Process.hpp"
#include "cpponly/cli/Project.hpp"

namespace only::cli {

std::string RunCommand::name() const {
    return "run";
}

std::string RunCommand::usage() const {
    return "run [--release]          Build, then start the website";
}

int RunCommand::run(const std::vector<std::string>& args, std::ostream& out) {
    const auto project = Project::find(std::filesystem::current_path());
    if (!project) {
        throw std::runtime_error("no cpponly project found here or in a parent directory");
    }
    project->writeEnvIfMissing();
    const std::string preset = !args.empty() && args.front() == "--release" ? "release" : "dev";
    if (const int code = BuildCommand::build(project->root(), preset, out); code != 0) {
        return code;
    }
    return Process::run({project->binary(preset).string(), project->root().string()}, project->root());
}

}
