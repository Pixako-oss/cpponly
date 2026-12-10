#include "cpponly/jobs/Time.hpp"

#include <ctime>
#include <format>

namespace only::jobs {

TimePoint Time::now() {
    return std::chrono::system_clock::now();
}

std::string Time::toSql(TimePoint value) {
    return std::format("{:%Y-%m-%d %H:%M:%S}", std::chrono::floor<std::chrono::seconds>(value));
}

TimePoint Time::fromSql(const std::string& value) {
    std::tm parts{};
    if (value.size() < 19 || std::sscanf(value.c_str(), "%d-%d-%d %d:%d:%d", &parts.tm_year, &parts.tm_mon, &parts.tm_mday, &parts.tm_hour, &parts.tm_min, &parts.tm_sec) != 6) {
        return TimePoint{};
    }
    parts.tm_year -= 1900;
    parts.tm_mon -= 1;
    return std::chrono::system_clock::from_time_t(timegm(&parts));
}

}
