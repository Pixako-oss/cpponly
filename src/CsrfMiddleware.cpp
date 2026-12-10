#include "cpponly/CsrfMiddleware.hpp"

#include <stdexcept>

#include "cpponly/Random.hpp"
#include "cpponly/Session.hpp"
#include "cpponly/Signer.hpp"

namespace only {

Response CsrfMiddleware::handle(Request& request, const Next& next) {
    Session* session = request.session();
    if (session == nullptr) {
        throw std::logic_error("CsrfMiddleware must run after SessionMiddleware");
    }
    auto token = session->get("_csrf");
    if (!token) {
        token = Random::token(32);
        session->put("_csrf", *token);
    }
    request.setAttribute("csrf_token", *token);
    request.shared()["csrf_token"] = *token;
    if (isSafe(request.method())) {
        return next(request);
    }
    auto supplied = request.input("_token");
    if (!supplied) {
        supplied = request.header("X-CSRF-Token");
    }
    if (!supplied || !Signer::equals(*supplied, *token)) {
        return Response::text("CSRF token mismatch", 419);
    }
    return next(request);
}

bool CsrfMiddleware::isSafe(const std::string& method) {
    return method == "GET" || method == "HEAD" || method == "OPTIONS";
}

}
