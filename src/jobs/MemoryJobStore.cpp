#include "cpponly/jobs/MemoryJobStore.hpp"

#include <algorithm>

namespace only::jobs {

std::int64_t MemoryJobStore::push(const PendingJob& job) {
    std::lock_guard lock(mutex);
    Entry entry;
    entry.record.id = ++lastId;
    entry.record.name = job.name;
    entry.record.payload = job.payload;
    entry.record.status = "queued";
    entry.record.maxAttempts = std::max(1, job.maxAttempts);
    entry.record.createdAt = Time::toSql(Time::now());
    entry.record.availableAt = Time::toSql(job.availableAt);
    entry.availableAt = job.availableAt;
    jobs.emplace(entry.record.id, entry);
    return lastId;
}

std::optional<JobRecord> MemoryJobStore::reserve(const std::string&) {
    std::lock_guard lock(mutex);
    const auto now = Time::now();
    Entry* chosen = nullptr;
    for (auto& [id, entry] : jobs) {
        if (entry.record.status == "queued" && entry.availableAt <= now && (!chosen || entry.availableAt < chosen->availableAt)) {
            chosen = &entry;
        }
    }
    if (!chosen) {
        return std::nullopt;
    }
    chosen->record.status = "running";
    chosen->record.attempts += 1;
    chosen->startedAt = now;
    chosen->record.startedAt = Time::toSql(now);
    return chosen->record;
}

void MemoryJobStore::finish(Entry& entry, const std::string& status, std::chrono::milliseconds took) {
    entry.record.status = status;
    entry.finishedAt = Time::now();
    entry.record.finishedAt = Time::toSql(entry.finishedAt);
    entry.record.durationMs = took.count();
}

void MemoryJobStore::complete(std::int64_t id, std::chrono::milliseconds took) {
    std::lock_guard lock(mutex);
    if (const auto found = jobs.find(id); found != jobs.end()) {
        finish(found->second, "done", took);
    }
}

void MemoryJobStore::retry(std::int64_t id, const std::string& error, TimePoint at, std::chrono::milliseconds took) {
    std::lock_guard lock(mutex);
    if (const auto found = jobs.find(id); found != jobs.end()) {
        auto& entry = found->second;
        entry.record.status = "queued";
        entry.record.error = error;
        entry.record.durationMs = took.count();
        entry.availableAt = at;
        entry.record.availableAt = Time::toSql(at);
    }
}

void MemoryJobStore::fail(std::int64_t id, const std::string& error, std::chrono::milliseconds took) {
    std::lock_guard lock(mutex);
    if (const auto found = jobs.find(id); found != jobs.end()) {
        found->second.record.error = error;
        finish(found->second, "failed", took);
    }
}

std::size_t MemoryJobStore::recover(std::chrono::seconds staleAfter) {
    std::lock_guard lock(mutex);
    std::size_t recovered = 0;
    const auto cutoff = Time::now() - staleAfter;
    for (auto& [id, entry] : jobs) {
        if (entry.record.status == "running" && entry.startedAt < cutoff) {
            entry.record.error = "The worker stopped while running this job";
            if (entry.record.attempts >= entry.record.maxAttempts) {
                finish(entry, "failed", std::chrono::milliseconds(0));
            } else {
                entry.record.status = "queued";
                entry.availableAt = Time::now();
            }
            ++recovered;
        }
    }
    return recovered;
}

std::size_t MemoryJobStore::prune(std::chrono::hours keep) {
    std::lock_guard lock(mutex);
    const auto cutoff = Time::now() - keep;
    return std::erase_if(jobs, [&](const auto& item) { const auto& status = item.second.record.status; return (status == "done" || status == "failed") && item.second.finishedAt < cutoff; });
}

TimePoint MemoryJobStore::schedule(const std::string& name, TimePoint firstRun) {
    std::lock_guard lock(mutex);
    return plans.try_emplace(name, ScheduleState{name, firstRun, std::nullopt}).first->second.nextRun;
}

bool MemoryJobStore::advance(const std::string& name, TimePoint expected, TimePoint next) {
    std::lock_guard lock(mutex);
    const auto found = plans.find(name);
    if (found == plans.end() || std::chrono::floor<std::chrono::seconds>(found->second.nextRun) != std::chrono::floor<std::chrono::seconds>(expected)) {
        return false;
    }
    found->second.nextRun = next;
    found->second.lastRun = Time::now();
    return true;
}

std::vector<JobRecord> MemoryJobStore::recent(std::size_t limit, const std::string& status) {
    std::lock_guard lock(mutex);
    std::vector<JobRecord> result;
    for (auto it = jobs.rbegin(); it != jobs.rend() && result.size() < limit; ++it) {
        if (status.empty() || it->second.record.status == status) {
            result.push_back(it->second.record);
        }
    }
    return result;
}

std::vector<ScheduleState> MemoryJobStore::schedules() {
    std::lock_guard lock(mutex);
    std::vector<ScheduleState> result;
    for (const auto& [name, state] : plans) {
        result.push_back(state);
    }
    return result;
}

std::map<std::string, std::int64_t> MemoryJobStore::counts() {
    std::lock_guard lock(mutex);
    std::map<std::string, std::int64_t> result = {{"queued", 0}, {"running", 0}, {"done", 0}, {"failed", 0}};
    for (const auto& [id, entry] : jobs) {
        result[entry.record.status] += 1;
    }
    return result;
}

}
