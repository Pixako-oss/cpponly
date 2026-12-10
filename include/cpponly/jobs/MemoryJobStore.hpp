#pragma once

#include <mutex>
#include <map>

#include "cpponly/jobs/JobStore.hpp"

namespace only::jobs {

class MemoryJobStore : public JobStore {
public:
    std::int64_t push(const PendingJob& job) override;
    std::optional<JobRecord> reserve(const std::string& worker) override;
    void complete(std::int64_t id, std::chrono::milliseconds took) override;
    void retry(std::int64_t id, const std::string& error, TimePoint at, std::chrono::milliseconds took) override;
    void fail(std::int64_t id, const std::string& error, std::chrono::milliseconds took) override;
    std::size_t recover(std::chrono::seconds staleAfter) override;
    std::size_t prune(std::chrono::hours keep) override;
    TimePoint schedule(const std::string& name, TimePoint firstRun) override;
    bool advance(const std::string& name, TimePoint expected, TimePoint next) override;
    std::vector<JobRecord> recent(std::size_t limit, const std::string& status = "") override;
    std::vector<ScheduleState> schedules() override;
    std::map<std::string, std::int64_t> counts() override;

private:
    struct Entry {
        JobRecord record;
        TimePoint availableAt;
        TimePoint startedAt;
        TimePoint finishedAt;
    };

    void finish(Entry& entry, const std::string& status, std::chrono::milliseconds took);

    std::mutex mutex;
    std::int64_t lastId = 0;
    std::map<std::int64_t, Entry> jobs;
    std::map<std::string, ScheduleState> plans;
};

}
