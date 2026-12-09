#include "cpponly/StaticFilesMiddleware.hpp"

#include <fstream>
#include <sstream>
#include <unordered_map>

namespace only {

StaticFilesMiddleware::StaticFilesMiddleware(std::filesystem::path root) : rootPath(std::filesystem::weakly_canonical(std::filesystem::absolute(std::move(root)))) {}

Response StaticFilesMiddleware::handle(Request& request, const Next& next) {
    if (request.method() != "GET" && request.method() != "HEAD") {
        return next(request);
    }
    const auto file = resolve(request.path());
    if (!file) {
        return next(request);
    }
    std::ifstream input(*file, std::ios::binary);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    Response response(200, buffer.str(), mimeType(*file));
    if (request.path().rfind("/build/", 0) == 0) {
        response.header("Cache-Control", "public, max-age=31536000, immutable");
    }
    return response;
}

std::optional<std::filesystem::path> StaticFilesMiddleware::resolve(const std::string& path) const {
    if (path.find('\0') != std::string::npos || path.find("..") != std::string::npos || path == "/") {
        return std::nullopt;
    }
    const auto file = std::filesystem::weakly_canonical(rootPath / std::filesystem::path(path).relative_path());
    const auto relative = file.lexically_relative(rootPath);
    if (relative.empty() || *relative.begin() == ".." || !std::filesystem::is_regular_file(file)) {
        return std::nullopt;
    }
    return file;
}

std::string StaticFilesMiddleware::mimeType(const std::filesystem::path& file) {
    static const std::unordered_map<std::string, std::string> types = {{".css", "text/css; charset=utf-8"}, {".js", "text/javascript; charset=utf-8"}, {".html", "text/html; charset=utf-8"}, {".txt", "text/plain; charset=utf-8"}, {".json", "application/json"}, {".svg", "image/svg+xml"}, {".png", "image/png"}, {".jpg", "image/jpeg"}, {".jpeg", "image/jpeg"}, {".gif", "image/gif"}, {".ico", "image/x-icon"}, {".webp", "image/webp"}, {".woff2", "font/woff2"}};
    const auto found = types.find(file.extension().string());
    return found == types.end() ? "application/octet-stream" : found->second;
}

}
