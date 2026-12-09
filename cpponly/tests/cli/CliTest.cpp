#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>

#include "cpponly/cli/AssetBuilder.hpp"
#include "cpponly/cli/Cli.hpp"
#include "cpponly/cli/CssMinifier.hpp"
#include "cpponly/cli/JsMinifier.hpp"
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

TEST_CASE("css minifier removes comments and whitespace but keeps meaning") {
    const auto css = only::cli::CssMinifier::minify("/* note */\nbody , p {\n  color : red ;\n  margin: 0 auto;\n}\n@media screen and (max-width: 600px) { a > b { width: calc(100% - 2px); } }\n/*! keep */\na::after { content: \"  a ; b  \"; background: url( img/a b.png ); }\n");
    REQUIRE(css.find("note") == std::string::npos);
    REQUIRE(css.find("body,p{color : red;margin: 0 auto}") != std::string::npos);
    REQUIRE(css.find("@media screen and (max-width: 600px){a>b{width: calc(100% - 2px)}}") != std::string::npos);
    REQUIRE(css.find("/*! keep */") != std::string::npos);
    REQUIRE(css.find("\"  a ; b  \"") != std::string::npos);
    REQUIRE(css.find("url(img/a b.png )") != std::string::npos);
}

TEST_CASE("js minifier strips comments and spaces without touching strings or regexes") {
    const auto js = only::cli::JsMinifier::minify("// header\nconst a = 1 + +b; // trailing\n/* block */ let s = \"// not a comment\";\nconst r = /ab+c\\/d/g.test(x) ? a / 2 : `t ${ a + 1 } // ${\"x\"}`;\nreturn a - -b;\n");
    REQUIRE(js.find("header") == std::string::npos);
    REQUIRE(js.find("trailing") == std::string::npos);
    REQUIRE(js.find("block") == std::string::npos);
    REQUIRE(js.find("const a=1+ +b;") != std::string::npos);
    REQUIRE(js.find("\"// not a comment\"") != std::string::npos);
    REQUIRE(js.find("/ab+c\\/d/g.test(x)?a / 2:`t ${a+1} // ${\"x\"}`;") != std::string::npos);
    REQUIRE(js.find("a- -b") != std::string::npos);
    REQUIRE(js.find('\n') != std::string::npos);
}

TEST_CASE("asset builder writes hashed files and a manifest") {
    const auto root = freshDirectory("assets");
    std::filesystem::create_directories(root / "assets" / "img");
    std::ofstream(root / "assets" / "app.css") << "body {  color: red;  }\n";
    std::ofstream(root / "assets" / "app.js") << "// x\nconsole.log( 1 );\n";
    std::ofstream(root / "assets" / "img" / "logo.svg") << "<svg/>";
    const auto report = only::cli::AssetBuilder(root / "assets", root / "public" / "build").build();
    REQUIRE(report.files == 3);
    REQUIRE(report.bytesOut < report.bytesIn);
    const auto manifest = nlohmann::json::parse(readFile(root / "public" / "build" / "manifest.json"));
    const std::string css = manifest.at("app.css");
    REQUIRE(css.rfind("/build/app.", 0) == 0);
    REQUIRE(readFile(root / "public" / css.substr(1)) == "body{color: red}");
    REQUIRE(manifest.at("img/logo.svg").get<std::string>().rfind("/build/img/logo.", 0) == 0);
    REQUIRE(only::cli::AssetBuilder::hash("a") != only::cli::AssetBuilder::hash("b"));
}

TEST_CASE("migration files split into statements outside quotes and comments") {
    const auto statements = only::cli::MigrateCommand::statements("-- users; table\nCREATE TABLE a (b VARCHAR(10) DEFAULT 'x;y');\nINSERT INTO a VALUES ('it''s');\n\n");
    REQUIRE(statements.size() == 2);
    REQUIRE(statements.at(0).find("'x;y'") != std::string::npos);
    REQUIRE(statements.at(1).rfind("INSERT", 0) == 0);
}
