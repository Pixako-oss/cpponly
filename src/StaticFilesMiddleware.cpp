#include "cpponly/StaticFilesMiddleware.hpp"

#include <format>
#include <fstream>
#include <mutex>
#include <shared_mutex>
#include <sstream>
#include <unordered_map>

namespace only {

struct StaticFilesMiddleware::Entry {
    std::uintmax_t size = 0;
    std::filesystem::file_time_type modified;
    std::string etag;
    std::string type;
    std::string body;
    bool cached = false;
};

struct StaticFilesMiddleware::Cache {
    StaticCacheLimits limits;
    std::shared_mutex mutex;
    std::unordered_map<std::string, std::shared_ptr<const Entry>> entries;
    std::uintmax_t bytes = 0;
};

StaticFilesMiddleware::StaticFilesMiddleware(std::filesystem::path root, StaticCacheLimits limits) : rootPath(std::filesystem::weakly_canonical(std::filesystem::absolute(std::move(root)))), cache(std::make_unique<Cache>()) {
    cache->limits = limits;
}

StaticFilesMiddleware::~StaticFilesMiddleware() = default;

Response StaticFilesMiddleware::handle(Request& request, const Next& next) {
    if (request.method() != "GET" && request.method() != "HEAD") {
        return next(request);
    }
    const auto file = resolve(request.path());
    if (!file) {
        return next(request);
    }
    const auto entry = load(request.path(), *file);
    if (!entry) {
        return next(request);
    }
    Response response(200, "", entry->type);
    response.header("ETag", entry->etag);
    if (request.path().rfind("/build/", 0) == 0) {
        response.header("Cache-Control", "public, max-age=31536000, immutable");
    } else {
        response.header("Cache-Control", "public, max-age=0, must-revalidate");
    }
    if (matches(request.header("If-None-Match").value_or(""), entry->etag)) {
        response.setStatus(304);
        return response;
    }
    response.setBody(entry->body);
    return response;
}

std::shared_ptr<const StaticFilesMiddleware::Entry> StaticFilesMiddleware::load(const std::string& key, const std::filesystem::path& file) const {
    std::error_code error;
    const auto size = std::filesystem::file_size(file, error);
    const auto modified = std::filesystem::last_write_time(file, error);
    if (error) {
        return nullptr;
    }
    {
        std::shared_lock lock(cache->mutex);
        const auto found = cache->entries.find(key);
        if (found != cache->entries.end() && found->second->size == size && found->second->modified == modified) {
            return found->second;
        }
    }
    auto entry = std::make_shared<Entry>();
    entry->size = size;
    entry->modified = modified;
    entry->type = mimeType(file);
    entry->etag = std::format("\"{:x}-{:x}\"", size, static_cast<std::uint64_t>(modified.time_since_epoch().count()));
    std::ifstream input(file, std::ios::binary);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    entry->body = std::move(buffer).str();
    std::unique_lock lock(cache->mutex);
    const auto found = cache->entries.find(key);
    if (found != cache->entries.end()) {
        cache->bytes -= found->second->body.size();
        cache->entries.erase(found);
    }
    if (size <= cache->limits.fileBytes && cache->bytes + size <= cache->limits.totalBytes) {
        entry->cached = true;
        cache->bytes += entry->body.size();
        cache->entries.emplace(key, entry);
    }
    return entry;
}

bool StaticFilesMiddleware::matches(const std::string& header, const std::string& etag) {
    if (header.empty()) {
        return false;
    }
    if (header == "*") {
        return true;
    }
    std::size_t start = 0;
    while (start < header.size()) {
        auto end = header.find(',', start);
        if (end == std::string::npos) {
            end = header.size();
        }
        auto token = header.substr(start, end - start);
        const auto first = token.find_first_not_of(" \t");
        const auto last = token.find_last_not_of(" \t");
        token = first == std::string::npos ? "" : token.substr(first, last - first + 1);
        if (token.rfind("W/", 0) == 0) {
            token = token.substr(2);
        }
        if (token == etag) {
            return true;
        }
        start = end + 1;
    }
    return false;
}

std::optional<std::filesystem::path> StaticFilesMiddleware::resolve(const std::string& path) const {
    if (path.find('\0') != std::string::npos || path == "/" || !isPublicPath(path)) {
        return std::nullopt;
    }
    const auto file = std::filesystem::weakly_canonical(rootPath / std::filesystem::path(path).relative_path());
    const auto relative = file.lexically_relative(rootPath);
    if (relative.empty() || *relative.begin() == ".." || !std::filesystem::is_regular_file(file)) {
        return std::nullopt;
    }
    return file;
}

bool StaticFilesMiddleware::isPublicPath(const std::string& path) {
    for (const auto& segment : std::filesystem::path(path).relative_path()) {
        const auto name = segment.string();
        if (name == ".." || (name.starts_with(".") && name != ".well-known")) {
            return false;
        }
    }
    return true;
}

std::string StaticFilesMiddleware::mimeType(const std::filesystem::path& file) {
    static const std::unordered_map<std::string, std::string> types = {{".css", "text/css; charset=utf-8"}, {".js", "text/javascript; charset=utf-8"}, {".html", "text/html; charset=utf-8"}, {".txt", "text/plain; charset=utf-8"}, {".json", "application/json"}, {".svg", "image/svg+xml"}, {".png", "image/png"}, {".jpg", "image/jpeg"}, {".jpeg", "image/jpeg"}, {".gif", "image/gif"}, {".ico", "image/x-icon"}, {".webp", "image/webp"}, {".woff2", "font/woff2"}};
    const auto found = types.find(file.extension().string());
    return found == types.end() ? "application/octet-stream" : found->second;
}

}
