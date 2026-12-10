#pragma once

#include <optional>
#include <string>

#include "cpponly/Middleware.hpp"

namespace only {

class Auth {
public:
    static void login(Request& request, const std::string& userId);
    static void logout(Request& request);
    static std::optional<std::string> id(const Request& request);
    static bool check(const Request& request);
    static Response intended(Request& request, const std::string& fallback = "/");
};

class RequireAuthMiddleware : public Middleware {
public:
    explicit RequireAuthMiddleware(std::string loginPath = "/login");

    Response handle(Request& request, const Next& next) override;

private:
    std::string loginPath;
};

}
