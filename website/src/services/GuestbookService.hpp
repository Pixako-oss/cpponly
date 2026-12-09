#pragma once

#include <cpponly/View.hpp>
#include <cpponly/live/Broadcaster.hpp>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

#include "models/Message.hpp"

namespace website {

class GuestbookService {
public:
    GuestbookService(const only::View& view, only::live::Broadcaster& live);

    nlohmann::json latest() const;
    Message post(const std::string& author, const std::string& body, const std::optional<std::string>& userId = std::nullopt);

private:
    const only::View& view;
    only::live::Broadcaster& live;
};

}
