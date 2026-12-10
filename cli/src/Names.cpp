#include "cpponly/cli/Names.hpp"

#include <regex>

namespace only::cli {

bool Names::isProjectName(const std::string& value) {
    static const std::regex pattern("^[a-z][a-z0-9_-]{0,63}$");
    return std::regex_match(value, pattern);
}

bool Names::isPackageName(const std::string& value) {
    static const std::regex pattern("^[a-z0-9]+(-[a-z0-9]+)*$");
    return value.size() <= 64 && std::regex_match(value, pattern);
}

}
