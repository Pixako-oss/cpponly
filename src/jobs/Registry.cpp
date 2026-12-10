#include "cpponly/jobs/Registry.hpp"

#include <algorithm>
#include <stdexcept>

namespace only::jobs {

JobContext::JobContext(const JobRecord& record) : record(record) {}

std::int64_t JobContext::id() const {
    return record.id;
}

const std::string& JobContext::name() const {
    return record.name;
}

const nlohmann::json& JobContext::payload() const {
    return record.payload;
}

int JobContext::attempt() const {
    return record.attempts;
}

bool JobContext::lastAttempt() const {
    return record.attempts >= record.maxAttempts;
}

std::chrono::seconds RetryPolicy::delayAfter(int attempt) const {
    const auto exponent = std::clamp(attempt - 1, 0, 20);
    const auto delay = backoff.count() * (std::int64_t{1} << exponent);
    return std::chrono::seconds(std::min<std::int64_t>(delay, maxBackoff.count()));
}

Registry& Registry::define(const std::string& name, Handler handler, RetryPolicy retry) {
    if (name.empty() || name.size() > 128) {
        throw std::invalid_argument("Job names must be 1 to 128 characters");
    }
    retry.maxAttempts = std::max(1, retry.maxAttempts);
    definitions[name] = Definition{name, std::move(handler), retry};
    return *this;
}

Registry& Registry::define(const std::string& name, std::shared_ptr<Job> job, RetryPolicy retry) {
    return define(name, [job](const JobContext& context) { job->handle(context); }, retry);
}

Registry& Registry::schedule(const std::string& name, Schedule when, nlohmann::json payload) {
    require(name);
    plans.push_back(Recurring{name, std::move(when), std::move(payload)});
    return *this;
}

const Definition* Registry::find(const std::string& name) const {
    const auto found = definitions.find(name);
    return found == definitions.end() ? nullptr : &found->second;
}

const Definition& Registry::require(const std::string& name) const {
    const auto* definition = find(name);
    if (!definition) {
        throw std::invalid_argument("No job is defined with the name " + name);
    }
    return *definition;
}

const std::vector<Recurring>& Registry::recurring() const {
    return plans;
}

std::vector<std::string> Registry::names() const {
    std::vector<std::string> result;
    for (const auto& [name, definition] : definitions) {
        result.push_back(name);
    }
    return result;
}

}
