#include "controllers/HomeController.hpp"

#include <cpponly/Session.hpp>

namespace website {

HomeController::HomeController(const only::View& view) : view(view) {}

only::Response HomeController::index(only::Request& request) {
    const auto name = request.session()->get("name").value_or("");
    return view.render("welcome", {{"csrf_token", request.attribute("csrf_token").value_or("")}, {"name", name}});
}

only::Response HomeController::greet(only::Request& request) {
    const auto name = request.input("name").value_or("");
    request.session()->put("name", name.substr(0, 64));
    return only::Response::redirect("/", 303);
}

}
