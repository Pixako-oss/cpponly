#include "cpponly/jobs/Queue.hpp"

namespace only::jobs {

Queue::Queue(std::shared_ptr<JobStore> store, const Registry& registry) : store(std::move(store)), registry(registry) {}

std::int64_t Queue::dispatch(const std::string& name, nlohmann::json payload) {
    return dispatchAt(Time::now(), name, std::move(payload));
}

std::int64_t Queue::dispatchIn(std::chrono::seconds delay, const std::string& name, nlohmann::json payload) {
    return dispatchAt(Time::now() + delay, name, std::move(payload));
}

std::int64_t Queue::dispatchAt(TimePoint at, const std::string& name, nlohmann::json payload) {
    const auto& definition = registry.require(name);
    const auto id = store->push(PendingJob{name, std::move(payload), at, definition.retry.maxAttempts});
    std::function<void()> notify;
    {
        std::lock_guard lock(mutex);
        notify = listener;
    }
    if (notify && at <= Time::now()) {
        notify();
    }
    return id;
}

void Queue::onDispatch(std::function<void()> callback) {
    std::lock_guard lock(mutex);
    listener = std::move(callback);
}

}
