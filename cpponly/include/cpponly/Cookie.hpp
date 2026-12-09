#pragma once

#include <optional>
#include <string>

namespace only {

class Cookie {
public:
    Cookie(std::string name, std::string value);

    Cookie& path(std::string value);
    Cookie& maxAge(int seconds);
    Cookie& httpOnly(bool value);
    Cookie& secure(bool value);
    Cookie& sameSite(std::string value);
    std::string serialize() const;

private:
    std::string cookieName;
    std::string cookieValue;
    std::string cookiePath = "/";
    std::optional<int> cookieMaxAge;
    bool isHttpOnly = true;
    bool isSecure = false;
    std::string sameSitePolicy = "Lax";
};

}
