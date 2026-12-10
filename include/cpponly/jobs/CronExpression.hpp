#pragma once

#include <bitset>
#include <string>

#include "cpponly/jobs/Time.hpp"

namespace only::jobs {

class CronExpression {
public:
    explicit CronExpression(const std::string& expression);

    bool matches(TimePoint value) const;
    TimePoint next(TimePoint after) const;
    const std::string& text() const;

private:
    static std::string expand(const std::string& expression);
    template <std::size_t Size>
    static std::bitset<Size> field(const std::string& text, int low, int high);

    std::string source;
    std::bitset<60> minuteSet;
    std::bitset<24> hourSet;
    std::bitset<32> daySet;
    std::bitset<13> monthSet;
    std::bitset<7> weekdaySet;
    bool anyDay = true;
    bool anyWeekday = true;
};

}
