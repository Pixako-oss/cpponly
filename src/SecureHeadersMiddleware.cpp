#include "cpponly/SecureHeadersMiddleware.hpp"

namespace only {

SecureHeadersMiddleware::SecureHeadersMiddleware(std::string contentSecurityPolicy) : contentSecurityPolicy(std::move(contentSecurityPolicy)) {}

SecureHeadersMiddleware& SecureHeadersMiddleware::strictTransport(std::chrono::seconds maxAge) {
    strictTransportSecurity = "max-age=" + std::to_string(maxAge.count()) + "; includeSubDomains";
    return *this;
}

Response SecureHeadersMiddleware::handle(Request& request, const Next& next) {
    Response response = next(request);
    response.headerIfMissing("X-Content-Type-Options", "nosniff");
    response.headerIfMissing("X-Frame-Options", "DENY");
    response.headerIfMissing("Referrer-Policy", "strict-origin-when-cross-origin");
    response.headerIfMissing("Content-Security-Policy", contentSecurityPolicy);
    if (!strictTransportSecurity.empty()) {
        response.headerIfMissing("Strict-Transport-Security", strictTransportSecurity);
    }
    return response;
}

}
