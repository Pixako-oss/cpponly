#pragma once

#include <string>

namespace only::cli {

class Names {
public:
    static bool isProjectName(const std::string& value);
    static bool isPackageName(const std::string& value);
};

}
