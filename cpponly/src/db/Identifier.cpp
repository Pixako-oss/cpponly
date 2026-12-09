#include "cpponly/db/Identifier.hpp"

#include <regex>
#include <stdexcept>

namespace only::db {

bool Identifier::isValid(const std::string& name) {
    static const std::regex pattern("^[A-Za-z_][A-Za-z0-9_]{0,63}$");
    return std::regex_match(name, pattern);
}

std::string Identifier::quote(const std::string& name) {
    if (!isValid(name)) {
        throw std::invalid_argument("Invalid SQL identifier: " + name);
    }
    return "`" + name + "`";
}

}
