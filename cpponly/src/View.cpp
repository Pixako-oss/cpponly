#include "cpponly/View.hpp"

#include <fstream>
#include <inja/inja.hpp>
#include <regex>
#include <stdexcept>

namespace only {

View::View(std::filesystem::path root) : rootPath(std::filesystem::weakly_canonical(std::filesystem::absolute(std::move(root)))) {}

Response View::render(const std::string& name, const nlohmann::json& data, int status) const {
    return Response::html(renderToString(name, data), status);
}

std::string View::renderToString(const std::string& name, const nlohmann::json& data) const {
    const auto file = resolve(name);
    if (!std::filesystem::is_regular_file(file)) {
        throw std::runtime_error("View not found: " + name);
    }
    nlohmann::json context = shared;
    if (data.is_object()) {
        context.update(data);
    }
    inja::Environment environment(rootPath.string() + "/");
    environment.set_html_autoescape(true);
    environment.set_throw_at_missing_includes(true);
    environment.add_callback("asset", 1, [this](inja::Arguments& arguments) { return asset(arguments.at(0)->get<std::string>()); });
    return environment.render_file(std::filesystem::relative(file, rootPath).string(), context);
}

bool View::exists(const std::string& name) const {
    try {
        return std::filesystem::is_regular_file(resolve(name));
    } catch (const std::invalid_argument&) {
        return false;
    }
}

void View::share(const std::string& key, nlohmann::json value) {
    shared[key] = std::move(value);
}

const std::filesystem::path& View::root() const {
    return rootPath;
}

void View::setManifest(std::filesystem::path file) {
    manifest = std::move(file);
}

std::string View::asset(const std::string& name) const {
    if (!manifest.empty() && std::filesystem::is_regular_file(manifest)) {
        std::ifstream input(manifest);
        const auto entries = nlohmann::json::parse(input, nullptr, false);
        if (entries.is_object() && entries.contains(name) && entries.at(name).is_string()) {
            return entries.at(name).get<std::string>();
        }
    }
    return "/build/" + name;
}

std::filesystem::path View::resolve(const std::string& name) const {
    static const std::regex allowed("^[A-Za-z0-9_-]+(/[A-Za-z0-9_-]+)*$");
    if (!std::regex_match(name, allowed)) {
        throw std::invalid_argument("Invalid view name: " + name);
    }
    const auto file = std::filesystem::weakly_canonical(rootPath / (name + ".html"));
    const auto relative = file.lexically_relative(rootPath);
    if (relative.empty() || *relative.begin() == "..") {
        throw std::invalid_argument("View outside of view root: " + name);
    }
    return file;
}

}
