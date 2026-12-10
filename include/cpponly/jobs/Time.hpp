#pragma once

#include <chrono>
#include <string>

namespace only::jobs {

using TimePoint = std::chrono::system_clock::time_point;

class Time {
public:
    static TimePoint now();
    static std::string toSql(TimePoint value);
    static TimePoint fromSql(const std::string& value);
};

}
