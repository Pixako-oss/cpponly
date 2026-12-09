#include "cpponly/Cookie.hpp"

namespace only {

Cookie::Cookie(std::string name, std::string value) : cookieName(std::move(name)), cookieValue(std::move(value)) {}

Cookie& Cookie::path(std::string value) {
    cookiePath = std::move(value);
    return *this;
}

Cookie& Cookie::maxAge(int seconds) {
    cookieMaxAge = seconds;
    return *this;
}

Cookie& Cookie::httpOnly(bool value) {
    isHttpOnly = value;
    return *this;
}

Cookie& Cookie::secure(bool value) {
    isSecure = value;
    return *this;
}

Cookie& Cookie::sameSite(std::string value) {
    sameSitePolicy = std::move(value);
    return *this;
}

std::string Cookie::serialize() const {
    std::string result = cookieName + "=" + cookieValue + "; Path=" + cookiePath;
    if (cookieMaxAge) {
        result += "; Max-Age=" + std::to_string(*cookieMaxAge);
    }
    if (isHttpOnly) {
        result += "; HttpOnly";
    }
    if (isSecure) {
        result += "; Secure";
    }
    if (!sameSitePolicy.empty()) {
        result += "; SameSite=" + sameSitePolicy;
    }
    return result;
}

}
