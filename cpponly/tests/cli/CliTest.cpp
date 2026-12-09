#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>

#include "cpponly/cli/Cli.hpp"
#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Names.hpp"
#include "cpponly/cli/Process.hpp"
#include "cpponly/cli/Project.hpp"
#include "cpponly/cli/Skeleton.hpp"

namespace {

std::filesystem::path freshDirectory(const std::string& name) {
    const auto path = std::filesystem::temp_directory_path() / ("cpponly-cli-" + name + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(path);
    return path;
}

std::string readFile(const std::filesystem::path& file) {
    std::ifstream input(file);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

}

TEST_CASE("names reject shell metacharacters and paths") {
    REQUIRE(only::cli::Names::isPackageName("fmt"));
    REQUIRE(only::cli::Names::isPackageName("boost-asio"));
    REQUIRE_FALSE(only::cli::Names::isPackageName("fmt; rm -rf ~"));
    REQUIRE_FALSE(only::cli::Names::isPackageName("https://github.com/x/y.git"));
    REQUIRE_FALSE(only::cli::Names::isPackageName("../x"));
    REQUIRE(only::cli::Names::isProjectName("my-site"));
    REQUIRE_FALSE(only::cli::Names::isProjectName("My Site"));
    REQUIRE_FALSE(only::cli::Names::isProjectName("$(id)"));
}

TEST_CASE("processes receive arguments literally, never through a shell") {
    REQUIRE(only::cli::Process::run({"test", "a; echo hacked", "=", "a; echo hacked"}) == 0);
    REQUIRE(only::cli::Process::run({"test", "$(id)", "=", "uid"}) == 1);
    REQUIRE(only::cli::Process::run({"false"}) == 1);
}

TEST_CASE("processes run in the requested directory") {
    const auto directory = freshDirectory("cwd");
    REQUIRE(only::cli::Process::run({"touch", "marker"}, directory) == 0);
    REQUIRE(std::filesystem::exists(directory / "marker"));
}

TEST_CASE("add writes a dependency to vcpkg.json once") {
    const auto manifest = freshDirectory("add") / "vcpkg.json";
    std::ofstream(manifest) << R"({"name": "site", "dependencies": ["openssl", {"name": "inja"}]})";
    REQUIRE(only::cli::AddCommand::addDependency(manifest, "fmt"));
    REQUIRE_FALSE(only::cli::AddCommand::addDependency(manifest, "fmt"));
    REQUIRE_FALSE(only::cli::AddCommand::addDependency(manifest, "inja"));
    const auto document = nlohmann::json::parse(readFile(manifest));
    REQUIRE(document["name"] == "site");
    REQUIRE(document["dependencies"].size() == 3);
}

TEST_CASE("the add command refuses invalid package names") {
    auto cli = only::cli::Cli::standard();
    std::ostringstream out;
    std::ostringstream err;
    REQUIRE(cli.run({"add", "x; rm -rf ~"}, out, err) == 1);
    REQUIRE(err.str().find("not a valid vcpkg port name") != std::string::npos);
}

TEST_CASE("new creates a project from the skeleton with its own name and key") {
    const auto target = freshDirectory("new") / "demo";
    only::cli::Skeleton::create(CPPONLY_SKELETON_FOR_TESTS, target, "demo");
    REQUIRE(only::cli::Project(target).writeEnvIfMissing());
    REQUIRE_FALSE(std::filesystem::exists(target / "build"));
    REQUIRE_FALSE(std::filesystem::exists(target / "Dockerfile"));
    REQUIRE(std::filesystem::exists(target / "views" / "welcome.html"));
    const only::cli::Project project(target);
    REQUIRE(project.name() == "demo");
    REQUIRE(nlohmann::json::parse(readFile(target / "vcpkg.json"))["name"] == "demo");
    REQUIRE(project.binary("dev") == target / "build" / "dev" / "demo");
    const auto env = readFile(target / ".env");
    REQUIRE(env.find("APP_KEY=") != std::string::npos);
    REQUIRE(env.find("APP_KEY=\n") == std::string::npos);
    REQUIRE_FALSE(project.writeEnvIfMissing());
    REQUIRE(only::cli::Project::find(target / "views")->root() == target);
}

TEST_CASE("new refuses to overwrite a non-empty directory") {
    const auto target = freshDirectory("existing");
    std::ofstream(target / "keep.txt") << "x";
    REQUIRE_THROWS(only::cli::Skeleton::create(CPPONLY_SKELETON_FOR_TESTS, target, "demo"));
}

TEST_CASE("unknown commands print usage and fail") {
    auto cli = only::cli::Cli::standard();
    std::ostringstream out;
    std::ostringstream err;
    REQUIRE(cli.run({"deploy"}, out, err) == 1);
    REQUIRE(err.str().find("Usage: only") != std::string::npos);
}
