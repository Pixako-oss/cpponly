#pragma once

#include <cpponly/Request.hpp>
#include <cpponly/Response.hpp>
#include <cpponly/View.hpp>

namespace website {

class AuthController {
public:
    explicit AuthController(const only::View& view);

    only::Response showLogin(only::Request& request);
    only::Response login(only::Request& request);
    only::Response showRegister(only::Request& request);
    only::Response registerUser(only::Request& request);
    only::Response logout(only::Request& request);
    only::Response account(only::Request& request);

private:
    static only::Response intended(only::Request& request);

    const only::View& view;
};

}
