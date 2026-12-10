#pragma once

#include <cpponly/db/Model.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace website {

class Message : public only::db::Model<Message> {
public:
    static constexpr std::string_view table = "messages";
    static inline const std::vector<std::string> fillable = {"author", "body"};
    static constexpr bool timestamps = true;
};

}
