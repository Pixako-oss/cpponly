#pragma once

#include "cpponly/Middleware.hpp"

namespace only {

class CsrfMiddleware : public Middleware {
public:
    Response handle(Request& request, const Next& next) override;

private:
    static bool isSafe(const std::string& method);
};

}
