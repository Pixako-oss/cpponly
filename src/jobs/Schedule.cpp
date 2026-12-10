#include "cpponly/jobs/Schedule.hpp"

#include <format>
#include <stdexcept>

namespace only::jobs {

Schedule::Schedule(std::chrono::seconds interval, std::optional<CronExpression> expression) : interval(interval), expression(std::move(expression)) {}

Schedule Schedule::every(std::chrono::seconds interval) {
    if (interval.count() < 1) {
        throw std::invalid_argument("A job interval must be at least one second");
    }
    return Schedule(interval, std::nullopt);
}

Schedule Schedule::cron(const std::string& expression) {
    return Schedule(std::chrono::seconds(0), CronExpression(expression));
}

Schedule Schedule::dailyAt(int hour, int minute) {
    return cron(std::format("{} {} * * *", minute, hour));
}

TimePoint Schedule::first(TimePoint now) const {
    return expression ? expression->next(now) : now;
}

TimePoint Schedule::next(TimePoint now) const {
    return expression ? expression->next(now) : now + interval;
}

std::string Schedule::describe() const {
    if (expression) {
        return "cron " + expression->text();
    }
    const auto seconds = interval.count();
    if (seconds % 86400 == 0) {
        return std::format("every {} day{}", seconds / 86400, seconds == 86400 ? "" : "s");
    }
    if (seconds % 3600 == 0) {
        return std::format("every {} hour{}", seconds / 3600, seconds == 3600 ? "" : "s");
    }
    if (seconds % 60 == 0) {
        return std::format("every {} minute{}", seconds / 60, seconds == 60 ? "" : "s");
    }
    return std::format("every {} second{}", seconds, seconds == 1 ? "" : "s");
}

}
