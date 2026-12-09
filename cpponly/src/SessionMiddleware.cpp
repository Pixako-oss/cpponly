#include "cpponly/SessionMiddleware.hpp"

#include "cpponly/Random.hpp"

namespace only {

SessionMiddleware::SessionMiddleware(std::shared_ptr<SessionStore> store, Signer signer, bool secureCookie, std::string cookieName) : store(std::move(store)), signer(std::move(signer)), secureCookie(secureCookie), cookieName(std::move(cookieName)) {}

Response SessionMiddleware::handle(Request& request, const Next& next) {
    auto session = open(request);
    session->ageFlash();
    request.setSession(session.get());
    auto& shared = request.shared();
    shared["errors"] = session->flashed("errors").is_object() ? session->flashed("errors") : nlohmann::json::object();
    shared["old"] = session->flashed("old").is_object() ? session->flashed("old") : nlohmann::json::object();
    shared["flash"] = session->flashed("status");
    Response response(500);
    try {
        response = next(request);
    } catch (...) {
        request.setSession(nullptr);
        throw;
    }
    request.setSession(nullptr);
    if (session->previousId()) {
        store->destroy(*session->previousId());
    }
    if (session->isDirty()) {
        store->save(*session);
    } else if (!session->isFresh()) {
        store->touch(*session);
    }
    if ((session->isFresh() && session->isDirty()) || session->previousId()) {
        response.cookie(Cookie(cookieName, signer.sign(session->id())).httpOnly(true).secure(secureCookie).sameSite("Lax"));
    }
    return response;
}

std::unique_ptr<Session> SessionMiddleware::open(const Request& request) const {
    if (const auto raw = request.cookie(cookieName)) {
        if (const auto id = signer.verify(*raw)) {
            if (auto session = store->load(*id)) {
                return session;
            }
        }
    }
    return std::make_unique<Session>(Random::token(32), std::unordered_map<std::string, std::string>{}, true);
}

}
