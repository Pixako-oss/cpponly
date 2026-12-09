#include "cpponly/SecureHeadersMiddleware.hpp"

namespace only {

SecureHeadersMiddleware::SecureHeadersMiddleware(std::string contentSecurityPolicy) : contentSecurityPolicy(std::move(contentSecurityPolicy)) {}

Response SecureHeadersMiddleware::handle(Request& request, const Next& next) {
    Response response = next(request);
    response.headerIfMissing("X-Content-Type-Options", "nosniff");
    response.headerIfMissing("X-Frame-Options", "DENY");
    response.headerIfMissing("Referrer-Policy", "strict-origin-when-cross-origin");
    response.headerIfMissing("Content-Security-Policy", contentSecurityPolicy);
    return response;
}

}
