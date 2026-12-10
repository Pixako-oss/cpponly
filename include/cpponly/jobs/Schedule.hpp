#pragma once

#include <chrono>
#include <optional>
#include <string>

#include "cpponly/jobs/CronExpression.hpp"

namespace only::jobs {

class Schedule {
public:
    static Schedule every(std::chrono::seconds interval);
    static Schedule cron(const std::string& expression);
    static Schedule dailyAt(int hour, int minute = 0);

    TimePoint first(TimePoint now) const;
    TimePoint next(TimePoint now) const;
    std::string describe() const;

private:
    Schedule(std::chrono::seconds interval, std::optional<CronExpression> expression);

    std::chrono::seconds interval;
    std::optional<CronExpression> expression;
};

}
