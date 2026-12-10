#include "cpponly/Request.hpp"

#include <algorithm>
#include <cctype>

#include "cpponly/HttpError.hpp"
#include "cpponly/Multipart.hpp"
#include "cpponly/UrlCodec.hpp"
#include "cpponly/Validator.hpp"

namespace only {

Request::Request(std::string method, std::string target) : httpMethod(std::move(method)), requestTarget(std::move(target)), started(std::chrono::steady_clock::now()) {
    const auto question = requestTarget.find('?');
    requestPath = UrlCodec::decode(std::string_view(requestTarget).substr(0, question), false);
    if (requestPath.empty() || requestPath.front() != '/') {
        requestPath.insert(requestPath.begin(), '/');
    }
    if (question != std::string::npos) {
        queryValues = UrlCodec::parseQuery(std::string_view(requestTarget).substr(question + 1));
    }
}

Request::~Request() = default;
Request::Request(Request&&) noexcept = default;
Request& Request::operator=(Request&&) noexcept = default;

const std::string& Request::method() const {
    return httpMethod;
}

const std::string& Request::target() const {
    return requestTarget;
}

const std::string& Request::path() const {
    return requestPath;
}

std::optional<std::string> Request::query(const std::string& key) const {
    const auto found = queryValues.find(key);
    if (found == queryValues.end()) {
        return std::nullopt;
    }
    return found->second;
}

const std::unordered_map<std::string, std::string>& Request::queries() const {
    return queryValues;
}

std::optional<std::string> Request::header(const std::string& name) const {
    const auto found = headers.find(lower(name));
    if (found == headers.end()) {
        return std::nullopt;
    }
    return found->second;
}

void Request::setHeader(const std::string& name, std::string value) {
    headers[lower(name)] = std::move(value);
}

void Request::addHeader(const std::string& name, const std::string& value) {
    const auto key = lower(name);
    const auto [found, inserted] = headers.try_emplace(key, value);
    if (!inserted) {
        found->second += (key == "cookie" ? "; " : ", ") + value;
    }
}

const std::string& Request::body() const {
    return content;
}

void Request::setBody(std::string value) {
    content = std::move(value);
    formCache.reset();
    jsonCache.reset();
    multipartCache.reset();
}

std::string Request::contentType() const {
    return lower(header("content-type").value_or(""));
}

const std::unordered_map<std::string, std::string>& Request::form() const {
    if (!formCache) {
        if (contentType().rfind("application/x-www-form-urlencoded", 0) == 0) {
            formCache = UrlCodec::parseQuery(content);
        } else if (contentType().rfind("multipart/form-data", 0) == 0) {
            formCache = multipart().fields;
        } else {
            formCache.emplace();
        }
    }
    return *formCache;
}

const MultipartData& Request::multipart() const {
    if (!multipartCache) {
        multipartCache = std::make_unique<MultipartData>();
        if (const auto boundary = Multipart::boundary(header("content-type").value_or(""))) {
            *multipartCache = Multipart::parse(content, *boundary);
        }
    }
    return *multipartCache;
}

const nlohmann::json& Request::json() const {
    if (!jsonCache) {
        if (contentType().rfind("application/json", 0) != 0 || content.empty()) {
            jsonCache = nlohmann::json::object();
        } else {
            jsonCache = nlohmann::json::parse(content, nullptr, false);
            if (jsonCache->is_discarded()) {
                jsonCache.reset();
                throw HttpError(400, "Malformed JSON body");
            }
        }
    }
    return *jsonCache;
}

std::optional<std::string> Request::input(const std::string& key) const {
    if (contentType().rfind("application/json", 0) == 0) {
        const auto& body = json();
        if (!body.is_object() || !body.contains(key) || body.at(key).is_null()) {
            return std::nullopt;
        }
        const auto& value = body.at(key);
        return value.is_string() ? value.get<std::string>() : value.dump();
    }
    const auto& fields = form();
    const auto found = fields.find(key);
    if (found == fields.end()) {
        return std::nullopt;
    }
    return found->second;
}

nlohmann::json Request::all() const {
    auto result = nlohmann::json::object();
    for (const auto& [key, value] : queryValues) {
        result[key] = value;
    }
    if (contentType().rfind("application/json", 0) == 0) {
        if (json().is_object()) {
            for (const auto& [key, value] : json().items()) {
                result[key] = value;
            }
        }
        return result;
    }
    for (const auto& [key, value] : form()) {
        result[key] = value;
    }
    return result;
}

std::optional<UploadedFile> Request::file(const std::string& name) const {
    for (const auto& upload : multipart().files) {
        if (upload.field() == name && !upload.filename().empty()) {
            return upload;
        }
    }
    return std::nullopt;
}

std::vector<UploadedFile> Request::files(const std::string& name) const {
    std::vector<UploadedFile> result;
    for (const auto& upload : multipart().files) {
        if (upload.field() == name && !upload.filename().empty()) {
            result.push_back(upload);
        }
    }
    return result;
}

nlohmann::json Request::validate(const std::map<std::string, std::string>& rules) const {
    return Validator::validate(all(), rules);
}

bool Request::wantsJson() const {
    const auto accept = lower(header("accept").value_or(""));
    return accept.find("application/json") != std::string::npos || header("x-live").has_value() || contentType().rfind("application/json", 0) == 0;
}

std::optional<std::string> Request::cookie(const std::string& name) const {
    const auto raw = header("cookie");
    if (!raw) {
        return std::nullopt;
    }
    std::string_view rest = *raw;
    while (!rest.empty()) {
        const auto semicolon = rest.find(';');
        std::string_view pair = rest.substr(0, semicolon);
        while (!pair.empty() && pair.front() == ' ') {
            pair.remove_prefix(1);
        }
        const auto equals = pair.find('=');
        if (equals != std::string_view::npos && pair.substr(0, equals) == name) {
            return std::string(pair.substr(equals + 1));
        }
        if (semicolon == std::string_view::npos) {
            break;
        }
        rest.remove_prefix(semicolon + 1);
    }
    return std::nullopt;
}

std::optional<std::string> Request::param(const std::string& name) const {
    const auto found = params.find(name);
    if (found == params.end()) {
        return std::nullopt;
    }
    return found->second;
}

void Request::setParams(std::unordered_map<std::string, std::string> values) {
    params = std::move(values);
}

std::optional<std::string> Request::attribute(const std::string& name) const {
    const auto found = attributes.find(name);
    if (found == attributes.end()) {
        return std::nullopt;
    }
    return found->second;
}

void Request::setAttribute(const std::string& name, std::string value) {
    attributes[name] = std::move(value);
}

nlohmann::json& Request::shared() {
    return viewData;
}

const nlohmann::json& Request::shared() const {
    return viewData;
}

const std::string& Request::remoteAddress() const {
    return remote;
}

void Request::setRemoteAddress(std::string value) {
    remote = std::move(value);
}

Session* Request::session() const {
    return currentSession;
}

void Request::setSession(Session* value) {
    currentSession = value;
}

std::chrono::steady_clock::time_point Request::startedAt() const {
    return started;
}

std::string Request::lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

}
