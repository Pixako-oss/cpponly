#pragma once

#include <string_view>

namespace only {

class Log {
public:
    static void info(std::string_view message);
    static void warning(std::string_view message);
    static void error(std::string_view message);

private:
    static void write(std::string_view level, std::string_view message);
};

}
