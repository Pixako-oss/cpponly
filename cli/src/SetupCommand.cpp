#include <filesystem>
#include <stdexcept>

#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Project.hpp"

namespace only::cli {

std::string SetupCommand::name() const {
    return "setup";
}

std::string SetupCommand::usage() const {
    return "setup                    Create .env from .env.example with a fresh APP_KEY";
}

int SetupCommand::run(const std::vector<std::string>&, std::ostream& out) {
    const auto project = Project::find(std::filesystem::current_path());
    if (!project) {
        throw std::runtime_error("no cpponly project found here or in a parent directory");
    }
    out << (project->writeEnvIfMissing() ? "Created .env with a new APP_KEY\n" : ".env already exists, left unchanged\n");
    return 0;
}

}
