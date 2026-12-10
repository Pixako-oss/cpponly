#include "services/GuestbookService.hpp"

#include <cpponly/HttpError.hpp>

namespace website {

GuestbookService::GuestbookService(const only::View& view, only::live::Broadcaster& live) : view(view), live(live) {}

nlohmann::json GuestbookService::latest() const {
    return Message::query().latest("id").limit(10).toJson();
}

Message GuestbookService::post(const std::string& author, const std::string& body, const std::optional<std::string>& userId) {
    if (author.empty() || body.empty() || author.size() > 64 || body.size() > 500) {
        throw only::HttpError(422, "Name and message are required (64 and 500 characters at most)");
    }
    only::db::Row values = {{"author", author}, {"body", body}};
    if (userId) {
        values["user_id"] = *userId;
    }
    auto message = Message::create(values);
    live.patch("home", "messages", view.renderToString("partials/messages", {{"messages", latest()}}));
    return message;
}

}
