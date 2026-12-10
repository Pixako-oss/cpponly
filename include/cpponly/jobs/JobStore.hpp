#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

#include "cpponly/jobs/Time.hpp"

namespace only::jobs {

struct PendingJob {
    std::string name;
    nlohmann::json payload = nlohmann::json::object();
    TimePoint availableAt = Time::now();
    int maxAttempts = 3;
};

struct JobRecord {
    std::int64_t id = 0;
    std::string name;
    nlohmann::json payload = nlohmann::json::object();
    std::string status;
    int attempts = 0;
    int maxAttempts = 1;
    std::string error;
    std::string createdAt;
    std::string availableAt;
    std::string startedAt;
    std::string finishedAt;
    std::optional<std::int64_t> durationMs;

    nlohmann::json toJson() const;
};

struct ScheduleState {
    std::string name;
    TimePoint nextRun;
    std::optional<TimePoint> lastRun;
};

class JobStore {
public:
    virtual ~JobStore() = default;
    virtual std::int64_t push(const PendingJob& job) = 0;
    virtual std::optional<JobRecord> reserve(const std::string& worker) = 0;
    virtual void complete(std::int64_t id, std::chrono::milliseconds took) = 0;
    virtual void retry(std::int64_t id, const std::string& error, TimePoint at, std::chrono::milliseconds took) = 0;
    virtual void fail(std::int64_t id, const std::string& error, std::chrono::milliseconds took) = 0;
    virtual std::size_t recover(std::chrono::seconds staleAfter) = 0;
    virtual std::size_t prune(std::chrono::hours keep) = 0;
    virtual TimePoint schedule(const std::string& name, TimePoint firstRun) = 0;
    virtual bool advance(const std::string& name, TimePoint expected, TimePoint next) = 0;
    virtual std::vector<JobRecord> recent(std::size_t limit, const std::string& status = "") = 0;
    virtual std::vector<ScheduleState> schedules() = 0;
    virtual std::map<std::string, std::int64_t> counts() = 0;
};

}
