#pragma once

#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>

#include "cpponly/Response.hpp"

namespace only {

class View {
public:
    explicit View(std::filesystem::path root);

    Response render(const std::string& name, const nlohmann::json& data = nlohmann::json::object(), int status = 200) const;
    std::string renderToString(const std::string& name, const nlohmann::json& data = nlohmann::json::object()) const;
    bool exists(const std::string& name) const;
    void share(const std::string& key, nlohmann::json value);
    const std::filesystem::path& root() const;
    void setManifest(std::filesystem::path file);
    std::string asset(const std::string& name) const;

private:
    std::filesystem::path resolve(const std::string& name) const;

    std::filesystem::path rootPath;
    nlohmann::json shared = nlohmann::json::object();
    std::filesystem::path manifest;
};

}
