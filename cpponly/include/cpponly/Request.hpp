#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <unordered_map>

namespace only {

class Session;

class Request {
public:
    Request(std::string method, std::string target);

    const std::string& method() const;
    const std::string& target() const;
    const std::string& path() const;
    std::optional<std::string> query(const std::string& key) const;
    const std::unordered_map<std::string, std::string>& queries() const;

    std::optional<std::string> header(const std::string& name) const;
    void setHeader(const std::string& name, std::string value);

    const std::string& body() const;
    void setBody(std::string value);
    std::optional<std::string> input(const std::string& key) const;
    std::optional<std::string> cookie(const std::string& name) const;

    std::optional<std::string> param(const std::string& name) const;
    void setParams(std::unordered_map<std::string, std::string> values);

    std::optional<std::string> attribute(const std::string& name) const;
    void setAttribute(const std::string& name, std::string value);

    Session* session() const;
    void setSession(Session* value);

    std::chrono::steady_clock::time_point startedAt() const;

private:
    static std::string lower(std::string value);

    std::string httpMethod;
    std::string requestTarget;
    std::string requestPath;
    std::unordered_map<std::string, std::string> queryValues;
    std::unordered_map<std::string, std::string> headers;
    std::string content;
    std::unordered_map<std::string, std::string> params;
    std::unordered_map<std::string, std::string> attributes;
    Session* currentSession = nullptr;
    std::chrono::steady_clock::time_point started;
};

}
