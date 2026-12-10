#include <filesystem>
#include <stdexcept>

#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Names.hpp"
#include "cpponly/cli/Project.hpp"
#include "cpponly/cli/Skeleton.hpp"

namespace only::cli {

std::string NewCommand::name() const {
    return "new";
}

std::string NewCommand::usage() const {
    return "new <name> [directory]   Create a website from the cpponly skeleton";
}

int NewCommand::run(const std::vector<std::string>& args, std::ostream& out) {
    if (args.empty() || args.size() > 2) {
        throw std::invalid_argument("usage: only " + usage());
    }
    const auto& projectName = args.at(0);
    if (!Names::isProjectName(projectName)) {
        throw std::invalid_argument("project names use lowercase letters, digits, - and _, and start with a letter");
    }
    const auto skeleton = Skeleton::locate();
    if (!skeleton) {
        throw std::runtime_error("cpponly skeleton not found; set CPPONLY_SKELETON");
    }
    const auto target = std::filesystem::absolute(args.size() == 2 ? std::filesystem::path(args.at(1)) : std::filesystem::path(projectName));
    Skeleton::create(*skeleton, target, projectName);
    Project(target).writeEnvIfMissing();
    out << "Created " << projectName << " in " << target.string() << "\n\n  cd " << target.string() << "\n  only run\n";
    return 0;
}

}
