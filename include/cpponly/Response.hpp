#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "cpponly/Cookie.hpp"

namespace only {

namespace live {
class EventStream;
}

struct FileBody {
    std::filesystem::path path;
    std::uint64_t offset = 0;
    std::uint64_t length = 0;
};

class Response {
public:
    explicit Response(int status = 200, std::string body = "", std::string contentType = "text/plain; charset=utf-8");

    static Response html(std::string body, int status = 200);
    static Response text(std::string body, int status = 200);
    static Response json(const nlohmann::json& value, int status = 200);
    static Response redirect(const std::string& location, int status = 302);
    static Response eventStream(std::shared_ptr<live::EventStream> stream);
    static Response file(FileBody body, std::string contentType, int status = 200);

    int status() const;
    void setStatus(int value);
    const std::string& body() const;
    void setBody(std::string value);
    std::string takeBody();

    Response& header(const std::string& name, std::string value);
    Response& headerIfMissing(const std::string& name, std::string value);
    std::optional<std::string> findHeader(const std::string& name) const;
    const std::vector<std::pair<std::string, std::string>>& headers() const;
    Response& cookie(const Cookie& value);
    const std::shared_ptr<live::EventStream>& stream() const;
    const std::optional<FileBody>& fileBody() const;
    std::uint64_t contentLength() const;

private:
    static bool sameName(const std::string& left, const std::string& right);

    int statusCode;
    std::string content;
    std::vector<std::pair<std::string, std::string>> headerList;
    std::shared_ptr<live::EventStream> events;
    std::optional<FileBody> attachment;
};

}
