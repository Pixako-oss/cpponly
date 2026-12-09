#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "cpponly/Middleware.hpp"

namespace only {

class StaticFilesMiddleware : public Middleware {
public:
    explicit StaticFilesMiddleware(std::filesystem::path root);

    Response handle(Request& request, const Next& next) override;

private:
    std::optional<std::filesystem::path> resolve(const std::string& path) const;
    static std::string mimeType(const std::filesystem::path& file);

    std::filesystem::path rootPath;
};

}
