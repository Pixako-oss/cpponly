#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "cpponly/jobs/Registry.hpp"

namespace only::jobs {

struct WorkerOptions {
    std::size_t threads = 1;
    std::chrono::milliseconds poll = std::chrono::seconds(1);
    std::chrono::seconds staleAfter = std::chrono::minutes(15);
    std::chrono::hours keepFinished = std::chrono::hours(24 * 14);
    std::string id;
};

class Worker {
public:
    Worker(std::shared_ptr<JobStore> store, const Registry& registry, WorkerOptions options = {});
    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;
    ~Worker();

    void start();
    void stop();
    void wake();
    bool runNext();
    std::size_t tick(TimePoint now = Time::now());
    void maintain();
    const std::string& id() const;

private:
    void work();
    void plan();
    void execute(const JobRecord& record);
    bool sleep(std::chrono::milliseconds duration);

    std::shared_ptr<JobStore> store;
    const Registry& registry;
    WorkerOptions options;
    std::atomic<bool> running = false;
    std::mutex mutex;
    std::condition_variable signal;
    std::vector<std::thread> threads;
    std::map<std::string, TimePoint> due;
    std::mutex planMutex;
};

}
