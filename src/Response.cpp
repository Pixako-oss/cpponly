#include "cpponly/Response.hpp"

#include <algorithm>
#include <cctype>

#include "cpponly/live/EventStream.hpp"

namespace only {

Response::Response(int status, std::string body, std::string contentType) : statusCode(status), content(std::move(body)) {
    header("Content-Type", std::move(contentType));
}

Response Response::html(std::string body, int status) {
    return Response(status, std::move(body), "text/html; charset=utf-8");
}

Response Response::text(std::string body, int status) {
    return Response(status, std::move(body), "text/plain; charset=utf-8");
}

Response Response::json(const nlohmann::json& value, int status) {
    return Response(status, value.dump(), "application/json");
}

Response Response::redirect(const std::string& location, int status) {
    Response response(status, "", "text/plain; charset=utf-8");
    response.header("Location", location);
    return response;
}

Response Response::eventStream(std::shared_ptr<live::EventStream> stream) {
    Response response(200, "", "text/event-stream");
    response.header("Cache-Control", "no-cache");
    response.header("X-Accel-Buffering", "no");
    response.events = std::move(stream);
    return response;
}

Response Response::file(FileBody body, std::string contentType, int status) {
    Response response(status, "", std::move(contentType));
    response.attachment = std::move(body);
    return response;
}

const std::shared_ptr<live::EventStream>& Response::stream() const {
    return events;
}

int Response::status() const {
    return statusCode;
}

void Response::setStatus(int value) {
    statusCode = value;
}

const std::string& Response::body() const {
    return content;
}

std::string Response::takeBody() {
    return std::move(content);
}

void Response::setBody(std::string value) {
    content = std::move(value);
}

Response& Response::header(const std::string& name, std::string value) {
    const auto found = std::find_if(headerList.begin(), headerList.end(), [&](const auto& entry) { return sameName(entry.first, name); });
    if (found == headerList.end()) {
        headerList.emplace_back(name, std::move(value));
    } else {
        found->second = std::move(value);
    }
    return *this;
}

Response& Response::headerIfMissing(const std::string& name, std::string value) {
    if (!findHeader(name)) {
        headerList.emplace_back(name, std::move(value));
    }
    return *this;
}

std::optional<std::string> Response::findHeader(const std::string& name) const {
    const auto found = std::find_if(headerList.begin(), headerList.end(), [&](const auto& entry) { return sameName(entry.first, name); });
    if (found == headerList.end()) {
        return std::nullopt;
    }
    return found->second;
}

const std::vector<std::pair<std::string, std::string>>& Response::headers() const {
    return headerList;
}

Response& Response::cookie(const Cookie& value) {
    headerList.emplace_back("Set-Cookie", value.serialize());
    return *this;
}

bool Response::sameName(const std::string& left, const std::string& right) {
    return std::equal(left.begin(), left.end(), right.begin(), right.end(), [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); });
}

const std::optional<FileBody>& Response::fileBody() const {
    return attachment;
}

std::uint64_t Response::contentLength() const {
    return attachment ? attachment->length : content.size();
}

}
