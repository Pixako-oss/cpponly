#include "cpponly/Validator.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>

namespace only {

ValidationError::ValidationError(nlohmann::json errors, nlohmann::json old) : HttpError(422, "The given data was invalid."), fieldErrors(std::move(errors)), oldInput(std::move(old)) {}

const nlohmann::json& ValidationError::errors() const {
    return fieldErrors;
}

const nlohmann::json& ValidationError::old() const {
    return oldInput;
}

namespace {

std::string text(const nlohmann::json& value) {
    if (value.is_string()) {
        return value.get<std::string>();
    }
    if (value.is_null()) {
        return "";
    }
    return value.dump();
}

bool isInteger(const std::string& value) {
    long long parsed = 0;
    const auto* end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, parsed);
    return !value.empty() && result.ec == std::errc() && result.ptr == end;
}

bool isNumber(const std::string& value) {
    if (value.empty()) {
        return false;
    }
    try {
        std::size_t used = 0;
        std::stod(value, &used);
        return used == value.size();
    } catch (const std::exception&) {
        return false;
    }
}

std::size_t characters(const std::string& value) {
    return static_cast<std::size_t>(std::count_if(value.begin(), value.end(), [](unsigned char c) { return (c & 0xC0) != 0x80; }));
}

}

nlohmann::json Validator::errors(const nlohmann::json& input, const Rules& rules) {
    auto result = nlohmann::json::object();
    for (const auto& [field, ruleText] : rules) {
        const auto list = split(ruleText, '|');
        const bool present = input.contains(field) && !input.at(field).is_null() && text(input.at(field)) != "";
        const auto value = present ? text(input.at(field)) : std::string();
        const bool numeric = std::find(list.begin(), list.end(), "integer") != list.end() || std::find(list.begin(), list.end(), "numeric") != list.end();
        std::vector<std::string> messages;
        for (const auto& rule : list) {
            const auto colon = rule.find(':');
            const auto name = rule.substr(0, colon);
            const auto argument = colon == std::string::npos ? std::string() : rule.substr(colon + 1);
            if (name == "required") {
                if (!present) {
                    messages.push_back("The " + label(field) + " field is required.");
                    break;
                }
                continue;
            }
            if (!present) {
                continue;
            }
            if (name == "email" && !isEmail(value)) {
                messages.push_back("The " + label(field) + " must be a valid email address.");
            } else if (name == "integer" && !isInteger(value)) {
                messages.push_back("The " + label(field) + " must be a whole number.");
            } else if (name == "numeric" && !isNumber(value)) {
                messages.push_back("The " + label(field) + " must be a number.");
            } else if (name == "min" && isNumber(argument)) {
                const double limit = std::stod(argument);
                if (numeric && isNumber(value) && std::stod(value) < limit) {
                    messages.push_back("The " + label(field) + " must be at least " + argument + ".");
                } else if (!numeric && static_cast<double>(characters(value)) < limit) {
                    messages.push_back("The " + label(field) + " must be at least " + argument + " characters.");
                }
            } else if (name == "max" && isNumber(argument)) {
                const double limit = std::stod(argument);
                if (numeric && isNumber(value) && std::stod(value) > limit) {
                    messages.push_back("The " + label(field) + " may not be greater than " + argument + ".");
                } else if (!numeric && static_cast<double>(characters(value)) > limit) {
                    messages.push_back("The " + label(field) + " may not be longer than " + argument + " characters.");
                }
            } else if (name == "in") {
                const auto options = split(argument, ',');
                if (std::find(options.begin(), options.end(), value) == options.end()) {
                    messages.push_back("The selected " + label(field) + " is invalid.");
                }
            } else if (name == "confirmed") {
                const auto confirmation = field + "_confirmation";
                if (!input.contains(confirmation) || text(input.at(confirmation)) != value) {
                    messages.push_back("The " + label(field) + " confirmation does not match.");
                }
            } else if (name == "alpha_dash" && !std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isalnum(c) != 0 || c == '-' || c == '_'; })) {
                messages.push_back("The " + label(field) + " may only contain letters, numbers, dashes and underscores.");
            }
        }
        if (!messages.empty()) {
            result[field] = messages;
        }
    }
    return result;
}

nlohmann::json Validator::validate(const nlohmann::json& input, const Rules& rules) {
    auto problems = errors(input, rules);
    if (!problems.empty()) {
        auto old = nlohmann::json::object();
        for (const auto& [key, value] : input.items()) {
            if (key.find("password") == std::string::npos && key != "_token") {
                old[key] = value;
            }
        }
        throw ValidationError(std::move(problems), std::move(old));
    }
    auto valid = nlohmann::json::object();
    for (const auto& [field, rule] : rules) {
        if (input.contains(field)) {
            valid[field] = input.at(field);
        }
    }
    return valid;
}

bool Validator::isEmail(const std::string& value) {
    const auto at = value.find('@');
    if (at == std::string::npos || at == 0 || at != value.rfind('@') || value.size() > 254) {
        return false;
    }
    const auto domain = value.substr(at + 1);
    const auto dot = domain.find('.');
    if (dot == std::string::npos || dot == 0 || domain.back() == '.' || domain.find("..") != std::string::npos) {
        return false;
    }
    return std::none_of(value.begin(), value.end(), [](unsigned char c) { return std::isspace(c) != 0 || c == '<' || c == '>' || c == '"' || c == ','; });
}

std::vector<std::string> Validator::split(const std::string& value, char separator) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (start <= value.size()) {
        const auto end = value.find(separator, start);
        const auto part = value.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (!part.empty()) {
            parts.push_back(part);
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return parts;
}

std::string Validator::label(const std::string& field) {
    std::string result = field;
    std::replace(result.begin(), result.end(), '_', ' ');
    return result;
}

}
