#pragma once

#include <filesystem>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>

#include "cpponly/Request.hpp"
#include "cpponly/Response.hpp"

namespace inja {
class Environment;
}

namespace only {

class View {
public:
    explicit View(std::filesystem::path root, bool cacheTemplates = false);
    ~View();
    View(const View&) = delete;
    View& operator=(const View&) = delete;

    Response render(const std::string& name, const nlohmann::json& data = nlohmann::json::object(), int status = 200) const;
    Response render(const Request& request, const std::string& name, const nlohmann::json& data = nlohmann::json::object(), int status = 200) const;
    std::string renderToString(const std::string& name, const nlohmann::json& data = nlohmann::json::object()) const;
    bool exists(const std::string& name) const;
    void share(const std::string& key, nlohmann::json value);
    const std::filesystem::path& root() const;
    void setManifest(std::filesystem::path file);
    void setCache(bool enabled);
    std::string asset(const std::string& name) const;
    static bool isViewName(const std::string& name);

private:
    struct Cache;

    std::filesystem::path resolve(const std::string& name) const;
    void configure(inja::Environment& environment) const;
    std::string renderFresh(const std::filesystem::path& relative, const nlohmann::json& context) const;

    std::filesystem::path rootPath;
    nlohmann::json shared = nlohmann::json::object();
    std::filesystem::path manifest;
    std::unique_ptr<Cache> cache;
};

}
