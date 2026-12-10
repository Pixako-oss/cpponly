#pragma once

#include <cpponly/db/Model.hpp>
#include <string>
#include <string_view>
#include <vector>

#include "models/Message.hpp"

namespace website {

class User : public only::db::Model<User> {
public:
    static constexpr std::string_view table = "users";
    static inline const std::vector<std::string> fillable = {"name", "email"};
    static inline const std::vector<std::string> hidden = {"password"};
    static constexpr bool timestamps = true;

    only::db::ModelQuery<Message> messages() const {
        return hasMany<Message>("user_id");
    }
};

}
