#include "controllers/HomeController.hpp"

#include <cpponly/HttpError.hpp>
#include <cpponly/Session.hpp>

namespace website {

HomeController::HomeController(const only::View& view, only::live::Broadcaster& live, std::shared_ptr<ClickCounter> counter, std::shared_ptr<GuestbookService> guestbook) : view(view), live(live), counter(std::move(counter)), guestbook(std::move(guestbook)) {}

only::Response HomeController::index(only::Request& request) {
    nlohmann::json data = {{"csrf_token", request.attribute("csrf_token").value_or("")}, {"name", request.session()->get("name").value_or("")}, {"clicks", counter->value()}, {"live_channels", "home"}, {"guestbook", guestbook != nullptr}, {"messages", nlohmann::json::array()}};
    if (guestbook) {
        data["messages"] = guestbook->latest();
    }
    return view.render("welcome", data);
}

only::Response HomeController::greet(only::Request& request) {
    const auto name = request.input("name").value_or("");
    request.session()->put("name", name.substr(0, 64));
    return only::Response::redirect("/", 303);
}

only::Response HomeController::click(only::Request& request) {
    const auto clicks = counter->increment();
    live.patch("home", "clicks", view.renderToString("partials/clicks", {{"clicks", clicks}}));
    return done(request);
}

only::Response HomeController::message(only::Request& request) {
    if (!guestbook) {
        throw only::HttpError(404, "Guestbook needs a database");
    }
    guestbook->post(request.input("author").value_or(""), request.input("body").value_or(""));
    return done(request);
}

only::Response HomeController::done(const only::Request& request) {
    if (request.header("X-Live")) {
        return only::Response(204, "");
    }
    return only::Response::redirect("/", 303);
}

}
