#include "cpponly/db/Identifier.hpp"

#include <stdexcept>

namespace only::db {

bool Identifier::isValid(const std::string& name) {
    if (name.empty() || name.size() > 64 || (name.front() >= '0' && name.front() <= '9')) {
        return false;
    }
    for (const char c : name) {
        const bool allowed = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        if (!allowed) {
            return false;
        }
    }
    return true;
}

std::string Identifier::quote(const std::string& name) {
    if (!isValid(name)) {
        throw std::invalid_argument("Invalid SQL identifier: " + name);
    }
    return "`" + name + "`";
}

}
