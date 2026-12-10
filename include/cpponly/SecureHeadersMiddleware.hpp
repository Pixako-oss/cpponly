#pragma once

#include <chrono>
#include <string>

#include "cpponly/Middleware.hpp"

namespace only {

class SecureHeadersMiddleware : public Middleware {
public:
    explicit SecureHeadersMiddleware(std::string contentSecurityPolicy = "default-src 'self'; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'");

    SecureHeadersMiddleware& strictTransport(std::chrono::seconds maxAge);
    Response handle(Request& request, const Next& next) override;

private:
    std::string contentSecurityPolicy;
    std::string strictTransportSecurity;
};

}
