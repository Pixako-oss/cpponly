#pragma once

#include <memory>

#include "cpponly/db/Database.hpp"
#include "cpponly/jobs/JobStore.hpp"

namespace only::db {

class MySqlJobStore : public jobs::JobStore {
public:
    explicit MySqlJobStore(std::shared_ptr<Database> database);

    void createTables();
    std::int64_t push(const jobs::PendingJob& job) override;
    std::optional<jobs::JobRecord> reserve(const std::string& worker) override;
    void complete(std::int64_t id, std::chrono::milliseconds took) override;
    void retry(std::int64_t id, const std::string& error, jobs::TimePoint at, std::chrono::milliseconds took) override;
    void fail(std::int64_t id, const std::string& error, std::chrono::milliseconds took) override;
    std::size_t recover(std::chrono::seconds staleAfter) override;
    std::size_t prune(std::chrono::hours keep) override;
    jobs::TimePoint schedule(const std::string& name, jobs::TimePoint firstRun) override;
    bool advance(const std::string& name, jobs::TimePoint expected, jobs::TimePoint next) override;
    std::vector<jobs::JobRecord> recent(std::size_t limit, const std::string& status = "") override;
    std::vector<jobs::ScheduleState> schedules() override;
    std::map<std::string, std::int64_t> counts() override;

private:
    static jobs::JobRecord record(const Row& row);

    std::shared_ptr<Database> database;
};

}
