#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include "cpponly/Middleware.hpp"

namespace only {

struct StaticCacheLimits {
    std::uintmax_t fileBytes = 2 * 1024 * 1024;
    std::uintmax_t totalBytes = 64 * 1024 * 1024;
};

class StaticFilesMiddleware : public Middleware {
public:
    explicit StaticFilesMiddleware(std::filesystem::path root, StaticCacheLimits limits = {});
    ~StaticFilesMiddleware() override;

    Response handle(Request& request, const Next& next) override;

private:
    struct Entry;
    struct Cache;

    std::optional<std::filesystem::path> resolve(const std::string& path) const;
    std::shared_ptr<const Entry> load(const std::string& key, const std::filesystem::path& file) const;
    static bool isPublicPath(const std::string& path);
    static std::string mimeType(const std::filesystem::path& file);
    static bool matches(const std::string& header, const std::string& etag);

    std::filesystem::path rootPath;
    std::unique_ptr<Cache> cache;
};

}
