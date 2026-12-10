#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <variant>

namespace only::db {

using Value = std::variant<std::nullptr_t, std::int64_t, double, std::string>;
using Row = std::unordered_map<std::string, Value>;

class Values {
public:
    static nlohmann::json toJson(const Value& value);
    static Value fromJson(const nlohmann::json& value);
    static std::string toString(const Value& value);
    static bool isNull(const Value& value);

    template <class T>
    static T as(const Value& value) {
        if constexpr (std::is_same_v<T, std::string>) {
            return toString(value);
        } else if constexpr (std::is_same_v<T, bool>) {
            return as<std::int64_t>(value) != 0;
        } else if constexpr (std::is_integral_v<T>) {
            if (const auto* number = std::get_if<std::int64_t>(&value)) {
                return static_cast<T>(*number);
            }
            if (const auto* real = std::get_if<double>(&value)) {
                return static_cast<T>(*real);
            }
            if (const auto* text = std::get_if<std::string>(&value)) {
                return static_cast<T>(std::stoll(*text));
            }
            throw std::runtime_error("NULL cannot be read as a number");
        } else if constexpr (std::is_floating_point_v<T>) {
            if (const auto* real = std::get_if<double>(&value)) {
                return static_cast<T>(*real);
            }
            if (const auto* number = std::get_if<std::int64_t>(&value)) {
                return static_cast<T>(*number);
            }
            if (const auto* text = std::get_if<std::string>(&value)) {
                return static_cast<T>(std::stod(*text));
            }
            throw std::runtime_error("NULL cannot be read as a number");
        } else {
            static_assert(std::is_same_v<T, void>, "Unsupported column type");
        }
    }

    template <class T>
    static Value from(T&& value) {
        using Plain = std::decay_t<T>;
        if constexpr (std::is_same_v<Plain, Value>) {
            return value;
        } else if constexpr (std::is_same_v<Plain, std::nullptr_t>) {
            return nullptr;
        } else if constexpr (std::is_same_v<Plain, bool>) {
            return static_cast<std::int64_t>(value ? 1 : 0);
        } else if constexpr (std::is_integral_v<Plain>) {
            return static_cast<std::int64_t>(value);
        } else if constexpr (std::is_floating_point_v<Plain>) {
            return static_cast<double>(value);
        } else {
            return std::string(std::forward<T>(value));
        }
    }
};

}
