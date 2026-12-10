#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Names.hpp"
#include "cpponly/cli/Project.hpp"

namespace only::cli {

std::string AddCommand::name() const {
    return "add";
}

std::string AddCommand::usage() const {
    return "add <vcpkg-port>         Add a dependency to vcpkg.json";
}

int AddCommand::run(const std::vector<std::string>& args, std::ostream& out) {
    if (args.size() != 1) {
        throw std::invalid_argument("usage: only " + usage());
    }
    if (!Names::isPackageName(args.front())) {
        throw std::invalid_argument("'" + args.front() + "' is not a valid vcpkg port name");
    }
    const auto project = Project::find(std::filesystem::current_path());
    if (!project) {
        throw std::runtime_error("no cpponly project found here or in a parent directory");
    }
    const bool added = addDependency(project->root() / "vcpkg.json", args.front());
    out << (added ? "Added " + args.front() + " to vcpkg.json; link it in CMakeLists.txt with find_package and target_link_libraries\n" : args.front() + " is already in vcpkg.json\n");
    return 0;
}

bool AddCommand::addDependency(const std::filesystem::path& manifest, const std::string& package) {
    nlohmann::json document = {{"dependencies", nlohmann::json::array()}};
    if (std::filesystem::exists(manifest)) {
        std::ifstream input(manifest);
        document = nlohmann::json::parse(input);
    }
    auto& dependencies = document["dependencies"];
    for (const auto& dependency : dependencies) {
        if ((dependency.is_string() && dependency == package) || (dependency.is_object() && dependency.value("name", "") == package)) {
            return false;
        }
    }
    dependencies.push_back(package);
    std::ofstream output(manifest, std::ios::trunc);
    output << document.dump(2) << "\n";
    return true;
}

}
