#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <mutex>

#include "cpponly/jobs/Registry.hpp"

namespace only::jobs {

class Queue {
public:
    Queue(std::shared_ptr<JobStore> store, const Registry& registry);

    std::int64_t dispatch(const std::string& name, nlohmann::json payload = nlohmann::json::object());
    std::int64_t dispatchIn(std::chrono::seconds delay, const std::string& name, nlohmann::json payload = nlohmann::json::object());
    std::int64_t dispatchAt(TimePoint at, const std::string& name, nlohmann::json payload = nlohmann::json::object());
    void onDispatch(std::function<void()> listener);

private:
    std::shared_ptr<JobStore> store;
    const Registry& registry;
    std::mutex mutex;
    std::function<void()> listener;
};

}
