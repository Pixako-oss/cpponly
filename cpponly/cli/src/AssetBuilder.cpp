#include "cpponly/cli/AssetBuilder.hpp"

#include <algorithm>
#include <cstdint>
#include <format>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <stdexcept>

#include "cpponly/cli/CssMinifier.hpp"
#include "cpponly/cli/JsMinifier.hpp"

namespace only::cli {

AssetBuilder::AssetBuilder(std::filesystem::path source, std::filesystem::path output) : source(std::move(source)), output(std::move(output)) {}

AssetReport AssetBuilder::build() const {
    AssetReport report;
    if (!std::filesystem::is_directory(source)) {
        return report;
    }
    if (output.filename() != "build") {
        throw std::invalid_argument("Asset output folder must be named build: " + output.string());
    }
    std::filesystem::remove_all(output);
    std::filesystem::create_directories(output);
    auto manifest = nlohmann::json::object();
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(source)) {
        if (entry.is_regular_file() && entry.path().filename().string().front() != '.') {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());
    for (const auto& file : files) {
        const auto relative = file.lexically_relative(source);
        const auto extension = file.extension().string();
        const auto original = read(file);
        std::string content = original;
        if (extension == ".css") {
            content = CssMinifier::minify(original);
        } else if (extension == ".js" || extension == ".mjs") {
            content = JsMinifier::minify(original);
        }
        const auto hashed = relative.parent_path() / (file.stem().string() + "." + hash(content) + extension);
        std::filesystem::create_directories((output / hashed).parent_path());
        std::ofstream(output / hashed, std::ios::binary) << content;
        manifest[relative.generic_string()] = "/build/" + hashed.generic_string();
        report.files += 1;
        report.bytesIn += original.size();
        report.bytesOut += content.size();
    }
    std::ofstream(output / "manifest.json") << manifest.dump(2) << "\n";
    return report;
}

std::string AssetBuilder::hash(std::string_view content) {
    std::uint64_t value = 1469598103934665603ULL;
    for (const unsigned char c : content) {
        value ^= c;
        value *= 1099511628211ULL;
    }
    return std::format("{:016x}", value).substr(0, 10);
}

std::string AssetBuilder::read(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

}
