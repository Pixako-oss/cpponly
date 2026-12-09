#include "cpponly/Request.hpp"

#include <algorithm>
#include <cctype>

#include "cpponly/UrlCodec.hpp"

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

const std::string& Request::body() const {
    return content;
}

void Request::setBody(std::string value) {
    content = std::move(value);
}

std::optional<std::string> Request::input(const std::string& key) const {
    const auto type = header("content-type");
    if (!type || lower(*type).rfind("application/x-www-form-urlencoded", 0) != 0) {
        return std::nullopt;
    }
    const auto form = UrlCodec::parseQuery(content);
    const auto found = form.find(key);
    if (found == form.end()) {
        return std::nullopt;
    }
    return found->second;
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
