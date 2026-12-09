#pragma once

#include "cpponly/Middleware.hpp"

namespace only {

class AccessLogMiddleware : public Middleware {
public:
    Response handle(Request& request, const Next& next) override;
};

}
