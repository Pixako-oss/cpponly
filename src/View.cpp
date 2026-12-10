#include "cpponly/View.hpp"

#include <fstream>
#include <inja/inja.hpp>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <unordered_map>

namespace only {

struct View::Cache {
    bool enabled = false;
    std::shared_mutex templatesMutex;
    std::unique_ptr<inja::Environment> environment;
    std::unordered_map<std::string, inja::Template> templates;
    std::mutex manifestMutex;
    std::filesystem::file_time_type manifestTime;
    nlohmann::json manifestEntries = nlohmann::json::object();
};

View::View(std::filesystem::path root, bool cacheTemplates) : rootPath(std::filesystem::weakly_canonical(std::filesystem::absolute(std::move(root)))), cache(std::make_unique<Cache>()) {
    cache->enabled = cacheTemplates;
}

View::~View() = default;

Response View::render(const std::string& name, const nlohmann::json& data, int status) const {
    return Response::html(renderToString(name, data), status);
}

Response View::render(const Request& request, const std::string& name, const nlohmann::json& data, int status) const {
    nlohmann::json context = {{"errors", nlohmann::json::object()}, {"old", nlohmann::json::object()}, {"flash", nullptr}, {"csrf_token", ""}};
    context.update(request.shared());
    if (data.is_object()) {
        context.update(data);
    }
    return Response::html(renderToString(name, context), status);
}

std::string View::renderToString(const std::string& name, const nlohmann::json& data) const {
    const auto file = resolve(name);
    nlohmann::json context = shared;
    if (data.is_object()) {
        context.update(data);
    }
    const auto relative = std::filesystem::relative(file, rootPath).generic_string();
    if (!cache->enabled) {
        if (!std::filesystem::is_regular_file(file)) {
            throw std::runtime_error("View not found: " + name);
        }
        return renderFresh(relative, context);
    }
    {
        std::shared_lock lock(cache->templatesMutex);
        if (const auto found = cache->templates.find(relative); found != cache->templates.end()) {
            return cache->environment->render(found->second, context);
        }
    }
    {
        std::unique_lock lock(cache->templatesMutex);
        if (!cache->templates.contains(relative)) {
            if (!std::filesystem::is_regular_file(file)) {
                throw std::runtime_error("View not found: " + name);
            }
            if (!cache->environment) {
                cache->environment = std::make_unique<inja::Environment>(rootPath.string() + "/");
                configure(*cache->environment);
            }
            cache->templates.emplace(relative, cache->environment->parse_template(relative));
        }
    }
    std::shared_lock lock(cache->templatesMutex);
    return cache->environment->render(cache->templates.at(relative), context);
}

std::string View::renderFresh(const std::filesystem::path& relative, const nlohmann::json& context) const {
    inja::Environment environment(rootPath.string() + "/");
    configure(environment);
    return environment.render_file(relative, context);
}

void View::configure(inja::Environment& environment) const {
    environment.set_html_autoescape(true);
    environment.set_throw_at_missing_includes(true);
    environment.add_callback("asset", 1, [this](inja::Arguments& arguments) { return asset(arguments.at(0)->get<std::string>()); });
    environment.set_include_callback([this, &environment](const std::filesystem::path&, const std::string& name) {
        const auto relative = std::filesystem::path(name).lexically_normal();
        if (relative.empty() || relative.is_absolute() || *relative.begin() == ".." || !std::filesystem::is_regular_file(rootPath / relative)) {
            throw inja::FileError("failed accessing file at '" + name + "'");
        }
        return environment.parse_template(relative);
    });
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

void View::setCache(bool enabled) {
    std::unique_lock lock(cache->templatesMutex);
    cache->enabled = enabled;
    cache->templates.clear();
    cache->environment.reset();
}

std::string View::asset(const std::string& name) const {
    std::error_code error;
    const auto time = std::filesystem::last_write_time(manifest, error);
    std::lock_guard lock(cache->manifestMutex);
    if (!error && time != cache->manifestTime) {
        std::ifstream input(manifest);
        auto entries = nlohmann::json::parse(input, nullptr, false);
        cache->manifestEntries = entries.is_object() ? std::move(entries) : nlohmann::json::object();
        cache->manifestTime = time;
    }
    if (const auto found = cache->manifestEntries.find(name); found != cache->manifestEntries.end() && found->is_string()) {
        return found->get<std::string>();
    }
    return "/build/" + name;
}

bool View::isViewName(const std::string& name) {
    if (name.empty() || name.front() == '/' || name.back() == '/') {
        return false;
    }
    char previous = '/';
    for (const char c : name) {
        const bool word = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!word && !(c == '/' && previous != '/')) {
            return false;
        }
        previous = c;
    }
    return true;
}

std::filesystem::path View::resolve(const std::string& name) const {
    if (!isViewName(name)) {
        throw std::invalid_argument("Invalid view name: " + name);
    }
    const auto file = (rootPath / (name + ".html")).lexically_normal();
    const auto relative = file.lexically_relative(rootPath);
    if (relative.empty() || *relative.begin() == "..") {
        throw std::invalid_argument("View outside of view root: " + name);
    }
    return file;
}

}
