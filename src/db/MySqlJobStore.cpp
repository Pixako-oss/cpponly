#include "cpponly/db/MySqlJobStore.hpp"

namespace only::db {

namespace {

const std::string columns = "`id`, `name`, `payload`, `status`, `attempts`, `max_attempts`, `error`, `created_at`, `available_at`, `started_at`, `finished_at`, `duration_ms`";

std::string text(const Row& row, const std::string& key) {
    const auto found = row.find(key);
    return found == row.end() || std::holds_alternative<std::nullptr_t>(found->second) ? std::string() : Values::toString(found->second);
}

std::string clip(const std::string& value) {
    return value.substr(0, 4000);
}

}

MySqlJobStore::MySqlJobStore(std::shared_ptr<Database> database) : database(std::move(database)) {}

void MySqlJobStore::createTables() {
    database->run("CREATE TABLE IF NOT EXISTS `cpponly_jobs` (`id` BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY, `name` VARCHAR(128) NOT NULL, `payload` MEDIUMTEXT NOT NULL, `status` VARCHAR(16) NOT NULL, `attempts` INT NOT NULL DEFAULT 0, `max_attempts` INT NOT NULL DEFAULT 1, `reserved_by` VARCHAR(128) NULL, `error` TEXT NULL, `created_at` DATETIME NOT NULL, `available_at` DATETIME NOT NULL, `started_at` DATETIME NULL, `finished_at` DATETIME NULL, `duration_ms` BIGINT NULL, INDEX `cpponly_jobs_ready` (`status`, `available_at`), INDEX `cpponly_jobs_finished` (`finished_at`))");
    database->run("CREATE TABLE IF NOT EXISTS `cpponly_job_schedules` (`name` VARCHAR(191) NOT NULL PRIMARY KEY, `next_run_at` DATETIME NOT NULL, `last_run_at` DATETIME NULL)");
}

std::int64_t MySqlJobStore::push(const jobs::PendingJob& job) {
    const auto result = database->run("INSERT INTO `cpponly_jobs` (`name`, `payload`, `status`, `max_attempts`, `created_at`, `available_at`) VALUES (?, ?, 'queued', ?, UTC_TIMESTAMP(), ?)", {job.name, job.payload.dump(), static_cast<std::int64_t>(std::max(1, job.maxAttempts)), jobs::Time::toSql(job.availableAt)});
    return static_cast<std::int64_t>(result.lastInsertId);
}

std::optional<jobs::JobRecord> MySqlJobStore::reserve(const std::string& worker) {
    const auto candidates = database->run("SELECT `id` FROM `cpponly_jobs` WHERE `status` = 'queued' AND `available_at` <= UTC_TIMESTAMP() ORDER BY `available_at`, `id` LIMIT 5");
    for (const auto& row : candidates.rows) {
        const auto id = Values::as<long long>(row.at("id"));
        const auto claimed = database->run("UPDATE `cpponly_jobs` SET `status` = 'running', `reserved_by` = ?, `attempts` = `attempts` + 1, `started_at` = UTC_TIMESTAMP() WHERE `id` = ? AND `status` = 'queued'", {worker, static_cast<std::int64_t>(id)});
        if (claimed.affectedRows == 1) {
            const auto rows = database->run("SELECT " + columns + " FROM `cpponly_jobs` WHERE `id` = ?", {static_cast<std::int64_t>(id)});
            if (!rows.rows.empty()) {
                return record(rows.rows.front());
            }
        }
    }
    return std::nullopt;
}

void MySqlJobStore::complete(std::int64_t id, std::chrono::milliseconds took) {
    database->run("UPDATE `cpponly_jobs` SET `status` = 'done', `reserved_by` = NULL, `finished_at` = UTC_TIMESTAMP(), `duration_ms` = ? WHERE `id` = ?", {static_cast<std::int64_t>(took.count()), id});
}

void MySqlJobStore::retry(std::int64_t id, const std::string& error, jobs::TimePoint at, std::chrono::milliseconds took) {
    database->run("UPDATE `cpponly_jobs` SET `status` = 'queued', `reserved_by` = NULL, `error` = ?, `available_at` = ?, `duration_ms` = ? WHERE `id` = ?", {clip(error), jobs::Time::toSql(at), static_cast<std::int64_t>(took.count()), id});
}

void MySqlJobStore::fail(std::int64_t id, const std::string& error, std::chrono::milliseconds took) {
    database->run("UPDATE `cpponly_jobs` SET `status` = 'failed', `reserved_by` = NULL, `error` = ?, `finished_at` = UTC_TIMESTAMP(), `duration_ms` = ? WHERE `id` = ?", {clip(error), static_cast<std::int64_t>(took.count()), id});
}

std::size_t MySqlJobStore::recover(std::chrono::seconds staleAfter) {
    const std::vector<Value> params = {static_cast<std::int64_t>(staleAfter.count())};
    const auto failed = database->run("UPDATE `cpponly_jobs` SET `status` = 'failed', `reserved_by` = NULL, `error` = 'The worker stopped while running this job', `finished_at` = UTC_TIMESTAMP() WHERE `status` = 'running' AND `started_at` < UTC_TIMESTAMP() - INTERVAL ? SECOND AND `attempts` >= `max_attempts`", params);
    const auto queued = database->run("UPDATE `cpponly_jobs` SET `status` = 'queued', `reserved_by` = NULL, `error` = 'The worker stopped while running this job', `available_at` = UTC_TIMESTAMP() WHERE `status` = 'running' AND `started_at` < UTC_TIMESTAMP() - INTERVAL ? SECOND", params);
    return static_cast<std::size_t>(failed.affectedRows + queued.affectedRows);
}

std::size_t MySqlJobStore::prune(std::chrono::hours keep) {
    return static_cast<std::size_t>(database->run("DELETE FROM `cpponly_jobs` WHERE `status` IN ('done', 'failed') AND `finished_at` < UTC_TIMESTAMP() - INTERVAL ? HOUR", {static_cast<std::int64_t>(keep.count())}).affectedRows);
}

jobs::TimePoint MySqlJobStore::schedule(const std::string& name, jobs::TimePoint firstRun) {
    database->run("INSERT IGNORE INTO `cpponly_job_schedules` (`name`, `next_run_at`) VALUES (?, ?)", {name, jobs::Time::toSql(firstRun)});
    const auto rows = database->run("SELECT `next_run_at` FROM `cpponly_job_schedules` WHERE `name` = ?", {name});
    return rows.rows.empty() ? firstRun : jobs::Time::fromSql(text(rows.rows.front(), "next_run_at"));
}

bool MySqlJobStore::advance(const std::string& name, jobs::TimePoint expected, jobs::TimePoint next) {
    return database->run("UPDATE `cpponly_job_schedules` SET `next_run_at` = ?, `last_run_at` = UTC_TIMESTAMP() WHERE `name` = ? AND `next_run_at` = ?", {jobs::Time::toSql(next), name, jobs::Time::toSql(expected)}).affectedRows == 1;
}

std::vector<jobs::JobRecord> MySqlJobStore::recent(std::size_t limit, const std::string& status) {
    std::vector<Value> params;
    std::string where;
    if (!status.empty()) {
        where = " WHERE `status` = ?";
        params.emplace_back(status);
    }
    params.emplace_back(static_cast<std::int64_t>(limit));
    std::vector<jobs::JobRecord> result;
    for (const auto& row : database->run("SELECT " + columns + " FROM `cpponly_jobs`" + where + " ORDER BY `id` DESC LIMIT ?", params).rows) {
        result.push_back(record(row));
    }
    return result;
}

std::vector<jobs::ScheduleState> MySqlJobStore::schedules() {
    std::vector<jobs::ScheduleState> result;
    for (const auto& row : database->run("SELECT `name`, `next_run_at`, `last_run_at` FROM `cpponly_job_schedules` ORDER BY `name`").rows) {
        const auto last = text(row, "last_run_at");
        result.push_back({text(row, "name"), jobs::Time::fromSql(text(row, "next_run_at")), last.empty() ? std::nullopt : std::optional(jobs::Time::fromSql(last))});
    }
    return result;
}

std::map<std::string, std::int64_t> MySqlJobStore::counts() {
    std::map<std::string, std::int64_t> result = {{"queued", 0}, {"running", 0}, {"done", 0}, {"failed", 0}};
    for (const auto& row : database->run("SELECT `status`, COUNT(*) AS `total` FROM `cpponly_jobs` GROUP BY `status`").rows) {
        result[text(row, "status")] = Values::as<long long>(row.at("total"));
    }
    return result;
}

jobs::JobRecord MySqlJobStore::record(const Row& row) {
    jobs::JobRecord job;
    job.id = Values::as<long long>(row.at("id"));
    job.name = text(row, "name");
    job.payload = nlohmann::json::parse(text(row, "payload"), nullptr, false);
    if (!job.payload.is_object()) {
        job.payload = nlohmann::json::object();
    }
    job.status = text(row, "status");
    job.attempts = static_cast<int>(Values::as<long long>(row.at("attempts")));
    job.maxAttempts = static_cast<int>(Values::as<long long>(row.at("max_attempts")));
    job.error = text(row, "error");
    job.createdAt = text(row, "created_at");
    job.availableAt = text(row, "available_at");
    job.startedAt = text(row, "started_at");
    job.finishedAt = text(row, "finished_at");
    if (const auto duration = text(row, "duration_ms"); !duration.empty()) {
        job.durationMs = std::stoll(duration);
    }
    return job;
}

}
