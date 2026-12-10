#pragma once

#include <chrono>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "cpponly/UploadedFile.hpp"

namespace only {

class Session;
struct MultipartData;

class Request {
public:
    Request(std::string method, std::string target);
    ~Request();
    Request(Request&&) noexcept;
    Request& operator=(Request&&) noexcept;

    const std::string& method() const;
    const std::string& target() const;
    const std::string& path() const;
    std::optional<std::string> query(const std::string& key) const;
    const std::unordered_map<std::string, std::string>& queries() const;

    std::optional<std::string> header(const std::string& name) const;
    void setHeader(const std::string& name, std::string value);
    void addHeader(const std::string& name, const std::string& value);

    const std::string& body() const;
    void setBody(std::string value);
    std::optional<std::string> input(const std::string& key) const;
    nlohmann::json all() const;
    const nlohmann::json& json() const;
    std::optional<UploadedFile> file(const std::string& name) const;
    std::vector<UploadedFile> files(const std::string& name) const;
    nlohmann::json validate(const std::map<std::string, std::string>& rules) const;
    bool wantsJson() const;
    std::optional<std::string> cookie(const std::string& name) const;

    std::optional<std::string> param(const std::string& name) const;
    void setParams(std::unordered_map<std::string, std::string> values);

    std::optional<std::string> attribute(const std::string& name) const;
    void setAttribute(const std::string& name, std::string value);
    nlohmann::json& shared();
    const nlohmann::json& shared() const;

    const std::string& remoteAddress() const;
    void setRemoteAddress(std::string value);

    Session* session() const;
    void setSession(Session* value);

    std::chrono::steady_clock::time_point startedAt() const;

private:
    static std::string lower(std::string value);
    std::string contentType() const;
    const std::unordered_map<std::string, std::string>& form() const;
    const MultipartData& multipart() const;

    std::string httpMethod;
    std::string requestTarget;
    std::string requestPath;
    std::unordered_map<std::string, std::string> queryValues;
    std::unordered_map<std::string, std::string> headers;
    std::string content;
    std::unordered_map<std::string, std::string> params;
    std::unordered_map<std::string, std::string> attributes;
    nlohmann::json viewData = nlohmann::json::object();
    std::string remote;
    Session* currentSession = nullptr;
    std::chrono::steady_clock::time_point started;
    mutable std::optional<std::unordered_map<std::string, std::string>> formCache;
    mutable std::optional<nlohmann::json> jsonCache;
    mutable std::unique_ptr<MultipartData> multipartCache;
};

}
