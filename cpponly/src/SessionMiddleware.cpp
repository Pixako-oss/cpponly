#include "cpponly/SessionMiddleware.hpp"

#include "cpponly/Random.hpp"

namespace only {

SessionMiddleware::SessionMiddleware(std::shared_ptr<SessionStore> store, Signer signer, bool secureCookie, std::string cookieName) : store(std::move(store)), signer(std::move(signer)), secureCookie(secureCookie), cookieName(std::move(cookieName)) {}

Response SessionMiddleware::handle(Request& request, const Next& next) {
    auto session = open(request);
    request.setSession(session.get());
    Response response = next(request);
    request.setSession(nullptr);
    store->save(*session);
    response.cookie(Cookie(cookieName, signer.sign(session->id())).httpOnly(true).secure(secureCookie).sameSite("Lax"));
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
    return std::make_unique<Session>(Random::token(32));
}

}
