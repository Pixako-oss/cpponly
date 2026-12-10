#include <filesystem>
#include <stdexcept>

#include "cpponly/cli/AssetBuilder.hpp"
#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Project.hpp"

namespace only::cli {

std::string AssetsCommand::name() const {
    return "assets";
}

std::string AssetsCommand::usage() const {
    return "assets                   Minify assets/ into public/build with hashed names";
}

int AssetsCommand::run(const std::vector<std::string>&, std::ostream& out) {
    const auto project = Project::find(std::filesystem::current_path());
    if (!project) {
        throw std::runtime_error("no cpponly project found here or in a parent directory");
    }
    build(project->root(), out);
    return 0;
}

void AssetsCommand::build(const std::filesystem::path& root, std::ostream& out) {
    if (!std::filesystem::is_directory(root / "assets")) {
        return;
    }
    const auto report = AssetBuilder(root / "assets", root / "public" / "build").build();
    const auto saved = report.bytesIn == 0 ? 0 : 100 - report.bytesOut * 100 / report.bytesIn;
    out << "Assets: " << report.files << " files, " << report.bytesIn << " -> " << report.bytesOut << " bytes (" << saved << "% smaller)\n" << std::flush;
}

}
