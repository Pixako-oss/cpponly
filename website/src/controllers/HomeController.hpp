#pragma once

#include <cpponly/Request.hpp>
#include <cpponly/Response.hpp>
#include <cpponly/View.hpp>

namespace website {

class HomeController {
public:
    explicit HomeController(const only::View& view);

    only::Response index(only::Request& request);
    only::Response greet(only::Request& request);

private:
    const only::View& view;
};

}
