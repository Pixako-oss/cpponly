#pragma once

#include <functional>

#include "cpponly/Request.hpp"
#include "cpponly/Response.hpp"

namespace only {

using Handler = std::function<Response(Request&)>;

}
