#include "cpponly/db/Value.hpp"

#include <format>
#include <limits>

namespace only::db {

nlohmann::json Values::toJson(const Value& value) {
    return std::visit([](const auto& inner) -> nlohmann::json { return inner; }, value);
}

Value Values::fromJson(const nlohmann::json& value) {
    if (value.is_null()) {
        return nullptr;
    }
    if (value.is_boolean()) {
        return static_cast<std::int64_t>(value.get<bool>() ? 1 : 0);
    }
    if (value.is_number_integer()) {
        return value.get<std::int64_t>();
    }
    if (value.is_number_float()) {
        return value.get<double>();
    }
    if (value.is_string()) {
        return value.get<std::string>();
    }
    return value.dump();
}

std::string Values::toString(const Value& value) {
    if (const auto* text = std::get_if<std::string>(&value)) {
        return *text;
    }
    if (const auto* number = std::get_if<std::int64_t>(&value)) {
        return std::to_string(*number);
    }
    if (const auto* real = std::get_if<double>(&value)) {
        return std::format("{}", *real);
    }
    return "";
}

bool Values::isNull(const Value& value) {
    return std::holds_alternative<std::nullptr_t>(value);
}

}
