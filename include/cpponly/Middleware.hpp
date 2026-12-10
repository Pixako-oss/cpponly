#pragma once

#include <functional>

#include "cpponly/Request.hpp"
#include "cpponly/Response.hpp"

namespace only {

using Next = std::function<Response(Request&)>;

class Middleware {
public:
    virtual ~Middleware() = default;
    virtual Response handle(Request& request, const Next& next) = 0;
};

}
