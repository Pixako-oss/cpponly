#include "controllers/AuthController.hpp"

#include <cpponly/Auth.hpp>
#include <cpponly/Password.hpp>
#include <cpponly/Session.hpp>
#include <cpponly/Validator.hpp>

#include "models/User.hpp"

namespace website {

AuthController::AuthController(const only::View& view) : view(view) {}

only::Response AuthController::showLogin(only::Request& request) {
    return view.render(request, "auth/login");
}

only::Response AuthController::login(only::Request& request) {
    const auto data = request.validate({{"email", "required|email"}, {"password", "required"}});
    auto user = User::where("email", data["email"].get<std::string>()).first();
    if (!user || !only::Password::verify(data["password"].get<std::string>(), user->get<std::string>("password"))) {
        throw only::ValidationError({{"email", {"These credentials do not match our records."}}}, {{"email", data["email"]}});
    }
    if (only::Password::needsRehash(user->get<std::string>("password"))) {
        user->set("password", only::Password::hash(data["password"].get<std::string>())).save();
    }
    only::Auth::login(request, std::to_string(user->get<std::int64_t>("id")));
    return intended(request);
}

only::Response AuthController::showRegister(only::Request& request) {
    return view.render(request, "auth/register");
}

only::Response AuthController::registerUser(only::Request& request) {
    const auto data = request.validate({{"name", "required|max:64"}, {"email", "required|email|max:191"}, {"password", "required|min:8|max:200|confirmed"}});
    if (User::where("email", data["email"].get<std::string>()).count() > 0) {
        throw only::ValidationError({{"email", {"That email is already registered."}}}, {{"name", data["name"]}, {"email", data["email"]}});
    }
    auto user = User().fill(data).set("password", only::Password::hash(data["password"].get<std::string>())).save();
    only::Auth::login(request, std::to_string(user.get<std::int64_t>("id")));
    request.session()->flash("status", "Welcome aboard, " + data["name"].get<std::string>() + "!");
    return only::Response::redirect("/account", 303);
}

only::Response AuthController::logout(only::Request& request) {
    only::Auth::logout(request);
    request.session()->flash("status", "You have been signed out.");
    return only::Response::redirect("/", 303);
}

only::Response AuthController::account(only::Request& request) {
    const auto user = User::findOrFail(only::Auth::id(request).value_or(""));
    const auto page = user.messages().latest("id").paginate(request, 5);
    return view.render(request, "auth/account", {{"user", user.toJson()}, {"messages", page.toJson()}});
}

only::Response AuthController::intended(only::Request& request) {
    auto* session = request.session();
    const auto target = session->get("_intended").value_or("/account");
    session->forget("_intended");
    return only::Response::redirect(target.rfind("/", 0) == 0 && target.rfind("//", 0) != 0 ? target : "/account", 303);
}

}
