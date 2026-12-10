#include "cpponly/jobs/CronExpression.hpp"

#include <ctime>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace only::jobs {

namespace {

std::tm local(TimePoint value) {
    const auto seconds = std::chrono::system_clock::to_time_t(value);
    std::tm parts{};
    localtime_r(&seconds, &parts);
    return parts;
}

int number(const std::string& text, const std::string& expression) {
    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos || text.size() > 4) {
        throw std::invalid_argument("Invalid cron expression: " + expression);
    }
    return std::stoi(text);
}

}

CronExpression::CronExpression(const std::string& expression) : source(expression) {
    std::istringstream stream(expand(expression));
    std::vector<std::string> parts;
    for (std::string part; stream >> part;) {
        parts.push_back(part);
    }
    if (parts.size() != 5) {
        throw std::invalid_argument("A cron expression needs five fields (minute hour day month weekday): " + expression);
    }
    minuteSet = field<60>(parts[0], 0, 59);
    hourSet = field<24>(parts[1], 0, 23);
    daySet = field<32>(parts[2], 1, 31);
    monthSet = field<13>(parts[3], 1, 12);
    auto weekdayBits = field<8>(parts[4], 0, 7);
    if (weekdayBits.test(7)) {
        weekdayBits.set(0);
    }
    for (std::size_t day = 0; day < 7; ++day) {
        weekdaySet.set(day, weekdayBits.test(day));
    }
    anyDay = parts[2] == "*";
    anyWeekday = parts[4] == "*";
}

std::string CronExpression::expand(const std::string& expression) {
    if (expression == "@hourly") {
        return "0 * * * *";
    }
    if (expression == "@daily" || expression == "@midnight") {
        return "0 0 * * *";
    }
    if (expression == "@weekly") {
        return "0 0 * * 0";
    }
    if (expression == "@monthly") {
        return "0 0 1 * *";
    }
    return expression;
}

template <std::size_t Size>
std::bitset<Size> CronExpression::field(const std::string& text, int low, int high) {
    std::bitset<Size> bits;
    std::stringstream list(text);
    for (std::string item; std::getline(list, item, ',');) {
        int step = 1;
        if (const auto slash = item.find('/'); slash != std::string::npos) {
            step = number(item.substr(slash + 1), text);
            item = item.substr(0, slash);
        }
        int first = low;
        int last = high;
        if (item != "*") {
            const auto dash = item.find('-');
            first = number(item.substr(0, dash), text);
            last = dash == std::string::npos ? (step > 1 ? high : first) : number(item.substr(dash + 1), text);
        }
        if (step < 1 || first < low || last > high || first > last) {
            throw std::invalid_argument("Cron field out of range: " + text);
        }
        for (int value = first; value <= last; value += step) {
            bits.set(static_cast<std::size_t>(value));
        }
    }
    return bits;
}

bool CronExpression::matches(TimePoint value) const {
    const auto parts = local(value);
    const bool day = daySet.test(static_cast<std::size_t>(parts.tm_mday));
    const bool weekday = weekdaySet.test(static_cast<std::size_t>(parts.tm_wday));
    const bool calendar = anyDay || anyWeekday ? day && weekday : day || weekday;
    return calendar && minuteSet.test(static_cast<std::size_t>(parts.tm_min)) && hourSet.test(static_cast<std::size_t>(parts.tm_hour)) && monthSet.test(static_cast<std::size_t>(parts.tm_mon + 1));
}

TimePoint CronExpression::next(TimePoint after) const {
    auto candidate = std::chrono::floor<std::chrono::minutes>(after) + std::chrono::minutes(1);
    const auto limit = candidate + std::chrono::days(366 * 5);
    while (candidate < limit) {
        if (matches(candidate)) {
            return candidate;
        }
        const auto parts = local(candidate);
        if (!monthSet.test(static_cast<std::size_t>(parts.tm_mon + 1)) || !hourSet.test(static_cast<std::size_t>(parts.tm_hour))) {
            candidate += std::chrono::minutes(60 - parts.tm_min);
        } else {
            candidate += std::chrono::minutes(1);
        }
    }
    throw std::invalid_argument("This cron expression never runs: " + source);
}

const std::string& CronExpression::text() const {
    return source;
}

}
