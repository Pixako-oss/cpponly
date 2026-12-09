#pragma once

#include <map>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "cpponly/HttpError.hpp"

namespace only {

class ValidationError : public HttpError {
public:
    ValidationError(nlohmann::json errors, nlohmann::json old);

    const nlohmann::json& errors() const;
    const nlohmann::json& old() const;

private:
    nlohmann::json fieldErrors;
    nlohmann::json oldInput;
};

class Validator {
public:
    using Rules = std::map<std::string, std::string>;

    static nlohmann::json errors(const nlohmann::json& input, const Rules& rules);
    static nlohmann::json validate(const nlohmann::json& input, const Rules& rules);
    static bool isEmail(const std::string& value);

private:
    static std::vector<std::string> split(const std::string& value, char separator);
    static std::string label(const std::string& field);
};

}
