#include "cpponly/Bytes.hpp"

#include <array>
#include <cctype>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace only {

std::uint64_t Bytes::parse(std::string_view text) {
    std::string value;
    for (const char c : text) {
        if (!std::isspace(static_cast<unsigned char>(c)) && c != '_') {
            value += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
    }
    std::size_t digits = 0;
    while (digits < value.size() && (std::isdigit(static_cast<unsigned char>(value[digits])) || value[digits] == '.')) {
        ++digits;
    }
    if (digits == 0) {
        throw std::invalid_argument("Not a size: " + std::string(text));
    }
    auto unit = value.substr(digits);
    if (unit.size() > 1 && unit.back() == 'B') {
        unit.pop_back();
    }
    if (unit.size() > 1 && unit.back() == 'I') {
        unit.pop_back();
    }
    static const std::string units = "BKMGTP";
    const auto power = unit.empty() ? 0 : units.find(unit);
    if (unit.size() > 1 || power == std::string::npos) {
        throw std::invalid_argument("Unknown size unit in " + std::string(text));
    }
    const double bytes = std::stod(value.substr(0, digits)) * std::pow(1024.0, static_cast<double>(power));
    if (!std::isfinite(bytes) || bytes < 0 || bytes >= static_cast<double>(std::numeric_limits<std::uint64_t>::max())) {
        throw std::invalid_argument("Size out of range: " + std::string(text));
    }
    return static_cast<std::uint64_t>(std::llround(bytes));
}

std::string Bytes::format(std::uint64_t bytes) {
    static const std::array<const char*, 6> names = {"B", "KB", "MB", "GB", "TB", "PB"};
    double size = static_cast<double>(bytes);
    std::size_t unit = 0;
    while (size >= 1024.0 && unit + 1 < names.size()) {
        size /= 1024.0;
        ++unit;
    }
    const auto whole = std::fabs(size - std::round(size)) < 0.05;
    auto number = whole ? std::to_string(std::llround(size)) : std::to_string(std::round(size * 10.0) / 10.0);
    if (!whole) {
        number = number.substr(0, number.find('.') + 2);
    }
    return number + " " + names.at(unit);
}

}
