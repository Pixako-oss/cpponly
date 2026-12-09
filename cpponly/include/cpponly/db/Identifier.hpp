#pragma once

#include <string>

namespace only::db {

class Identifier {
public:
    static bool isValid(const std::string& name);
    static std::string quote(const std::string& name);
};

}
