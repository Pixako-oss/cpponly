#include "cpponly/jobs/Worker.hpp"

#include <format>
#include <unistd.h>

#include "cpponly/Log.hpp"
#include "cpponly/Random.hpp"

namespace only::jobs {

namespace {

std::string defaultId() {
    char host[256] = {};
    gethostname(host, sizeof(host) - 1);
    return std::format("{}-{}-{}", host, getpid(), Random::token(4));
}

}

Worker::Worker(std::shared_ptr<JobStore> store, const Registry& registry, WorkerOptions options) : store(std::move(store)), registry(registry), options(std::move(options)) {
    if (this->options.id.empty()) {
        this->options.id = defaultId();
    }
    this->options.threads = std::max<std::size_t>(1, this->options.threads);
}

Worker::~Worker() {
    stop();
}

void Worker::start() {
    if (running.exchange(true)) {
        return;
    }
    maintain();
    threads.emplace_back([this] { plan(); });
    for (std::size_t index = 0; index < options.threads; ++index) {
        threads.emplace_back([this] { work(); });
    }
    Log::info(std::format("Job worker {} started with {} thread{} and {} scheduled job{}", options.id, options.threads, options.threads == 1 ? "" : "s", registry.recurring().size(), registry.recurring().size() == 1 ? "" : "s"));
}

void Worker::stop() {
    if (!running.exchange(false)) {
        return;
    }
    signal.notify_all();
    for (auto& thread : threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    threads.clear();
    Log::info("Job worker " + options.id + " stopped");
}

void Worker::wake() {
    signal.notify_all();
}

bool Worker::sleep(std::chrono::milliseconds duration) {
    std::unique_lock lock(mutex);
    signal.wait_for(lock, duration, [this] { return !running.load(); });
    return running.load();
}

void Worker::work() {
    while (running.load()) {
        bool ran = false;
        try {
            ran = runNext();
        } catch (const std::exception& error) {
            Log::error(std::string("Job worker could not reach the queue: ") + error.what());
        }
        if (!ran && !sleep(options.poll)) {
            return;
        }
    }
}

void Worker::plan() {
    auto lastMaintenance = std::chrono::steady_clock::now();
    while (running.load()) {
        try {
            if (tick() > 0) {
                wake();
            }
            if (std::chrono::steady_clock::now() - lastMaintenance > std::chrono::minutes(1)) {
                maintain();
                lastMaintenance = std::chrono::steady_clock::now();
            }
        } catch (const std::exception& error) {
            Log::error(std::string("Job scheduler failed: ") + error.what());
        }
        if (!sleep(options.poll)) {
            return;
        }
    }
}

std::size_t Worker::tick(TimePoint now) {
    std::lock_guard lock(planMutex);
    std::size_t queued = 0;
    for (const auto& plan : registry.recurring()) {
        const auto key = plan.name + "|" + plan.payload.dump();
        if (const auto cached = due.find(key); cached != due.end() && cached->second > now) {
            continue;
        }
        const auto stored = store->schedule(key, plan.schedule.first(now));
        if (stored > now) {
            due[key] = stored;
            continue;
        }
        const auto next = plan.schedule.next(now);
        if (store->advance(key, stored, next)) {
            store->push(PendingJob{plan.name, plan.payload, now, registry.require(plan.name).retry.maxAttempts});
            ++queued;
        }
        due.erase(key);
    }
    return queued;
}

void Worker::maintain() {
    if (const auto recovered = store->recover(options.staleAfter); recovered > 0) {
        Log::warning(std::format("Requeued {} job{} left running by a stopped worker", recovered, recovered == 1 ? "" : "s"));
    }
    store->prune(options.keepFinished);
}

bool Worker::runNext() {
    const auto record = store->reserve(options.id);
    if (!record) {
        return false;
    }
    execute(*record);
    return true;
}

void Worker::execute(const JobRecord& record) {
    const auto started = std::chrono::steady_clock::now();
    const auto took = [&started] { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started); };
    const auto* definition = registry.find(record.name);
    if (!definition) {
        store->fail(record.id, "No handler is defined for this job", took());
        Log::error(std::format("Job {} #{} failed: no handler is defined", record.name, record.id));
        return;
    }
    try {
        definition->handler(JobContext(record));
        store->complete(record.id, took());
        Log::info(std::format("Job {} #{} done in {}ms", record.name, record.id, took().count()));
    } catch (const std::exception& error) {
        const std::string message = error.what();
        if (record.attempts < record.maxAttempts) {
            const auto delay = definition->retry.delayAfter(record.attempts);
            store->retry(record.id, message, Time::now() + delay, took());
            Log::warning(std::format("Job {} #{} failed on attempt {} of {}, retrying in {}s: {}", record.name, record.id, record.attempts, record.maxAttempts, delay.count(), message));
        } else {
            store->fail(record.id, message, took());
            Log::error(std::format("Job {} #{} failed after {} attempt{}: {}", record.name, record.id, record.attempts, record.attempts == 1 ? "" : "s", message));
        }
    }
}

const std::string& Worker::id() const {
    return options.id;
}

}
