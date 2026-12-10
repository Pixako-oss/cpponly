#include "cpponly/jobs/JobStore.hpp"

namespace only::jobs {

nlohmann::json JobRecord::toJson() const {
    auto optional = [](const std::string& value) { return value.empty() ? nlohmann::json(nullptr) : nlohmann::json(value); };
    return {{"id", id}, {"name", name}, {"payload", payload}, {"status", status}, {"attempts", attempts}, {"max_attempts", maxAttempts}, {"error", optional(error)}, {"created_at", createdAt}, {"available_at", availableAt}, {"started_at", optional(startedAt)}, {"finished_at", optional(finishedAt)}, {"duration_ms", durationMs ? nlohmann::json(*durationMs) : nlohmann::json(nullptr)}};
}

}
