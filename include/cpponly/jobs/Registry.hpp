#pragma once

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "cpponly/jobs/JobStore.hpp"
#include "cpponly/jobs/Schedule.hpp"

namespace only::jobs {

class JobContext {
public:
    explicit JobContext(const JobRecord& record);

    std::int64_t id() const;
    const std::string& name() const;
    const nlohmann::json& payload() const;
    int attempt() const;
    bool lastAttempt() const;

private:
    const JobRecord& record;
};

class Job {
public:
    virtual ~Job() = default;
    virtual void handle(const JobContext& context) = 0;
};

struct RetryPolicy {
    int maxAttempts = 3;
    std::chrono::seconds backoff = std::chrono::seconds(30);
    std::chrono::seconds maxBackoff = std::chrono::hours(1);

    std::chrono::seconds delayAfter(int attempt) const;
};

struct Definition {
    std::string name;
    std::function<void(const JobContext&)> handler;
    RetryPolicy retry;
};

struct Recurring {
    std::string name;
    Schedule schedule;
    nlohmann::json payload;
};

class Registry {
public:
    using Handler = std::function<void(const JobContext&)>;

    Registry& define(const std::string& name, Handler handler, RetryPolicy retry = {});
    Registry& define(const std::string& name, std::shared_ptr<Job> job, RetryPolicy retry = {});
    Registry& schedule(const std::string& name, Schedule when, nlohmann::json payload = nlohmann::json::object());

    const Definition* find(const std::string& name) const;
    const Definition& require(const std::string& name) const;
    const std::vector<Recurring>& recurring() const;
    std::vector<std::string> names() const;

private:
    std::map<std::string, Definition> definitions;
    std::vector<Recurring> plans;
};

}
