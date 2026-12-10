#include "cpponly/Auth.hpp"

#include <stdexcept>

#include "cpponly/Session.hpp"
#include "cpponly/UrlCodec.hpp"

namespace only {

namespace {

Session& requireSession(const Request& request) {
    if (request.session() == nullptr) {
        throw std::logic_error("Auth needs SessionMiddleware");
    }
    return *request.session();
}

}

void Auth::login(Request& request, const std::string& userId) {
    auto& session = requireSession(request);
    session.regenerate();
    session.put("_auth_id", userId);
    session.forget("_csrf");
    request.shared()["auth_id"] = userId;
}

void Auth::logout(Request& request) {
    requireSession(request).invalidate();
    request.shared()["auth_id"] = nullptr;
}

std::optional<std::string> Auth::id(const Request& request) {
    if (request.session() == nullptr) {
        return std::nullopt;
    }
    return request.session()->get("_auth_id");
}

bool Auth::check(const Request& request) {
    return id(request).has_value();
}

Response Auth::intended(Request& request, const std::string& fallback) {
    auto& session = requireSession(request);
    const auto target = session.get("_intended");
    session.forget("_intended");
    return Response::redirect(target && UrlCodec::isLocalPath(*target) ? *target : fallback, 303);
}

RequireAuthMiddleware::RequireAuthMiddleware(std::string loginPath) : loginPath(std::move(loginPath)) {}

Response RequireAuthMiddleware::handle(Request& request, const Next& next) {
    if (Auth::check(request)) {
        return next(request);
    }
    if (request.wantsJson()) {
        return Response::json({{"message", "Unauthenticated."}}, 401);
    }
    if (request.method() == "GET" && request.session() != nullptr) {
        request.session()->put("_intended", request.target());
    }
    return Response::redirect(loginPath, 303);
}

}
