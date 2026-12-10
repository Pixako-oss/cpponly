#pragma once

#include <memory>
#include <string>

#include "cpponly/Middleware.hpp"
#include "cpponly/SessionStore.hpp"
#include "cpponly/Signer.hpp"

namespace only {

class SessionMiddleware : public Middleware {
public:
    SessionMiddleware(std::shared_ptr<SessionStore> store, Signer signer, bool secureCookie, std::string cookieName = "cpponly_session");

    Response handle(Request& request, const Next& next) override;

private:
    std::unique_ptr<Session> open(const Request& request) const;

    std::shared_ptr<SessionStore> store;
    Signer signer;
    bool secureCookie;
    std::string cookieName;
};

}
