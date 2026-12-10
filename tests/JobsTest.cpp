#include <catch2/catch_test_macros.hpp>
#include <atomic>
#include <cstdlib>
#include <stdexcept>
#include <thread>

#include "cpponly/Config.hpp"
#include "cpponly/db/MySqlJobStore.hpp"
#include "cpponly/jobs/MemoryJobStore.hpp"
#include "cpponly/jobs/Queue.hpp"
#include "cpponly/jobs/Worker.hpp"

using namespace only::jobs;

namespace {

TimePoint local(int year, int month, int day, int hour, int minute) {
    std::tm parts{};
    parts.tm_year = year - 1900;
    parts.tm_mon = month - 1;
    parts.tm_mday = day;
    parts.tm_hour = hour;
    parts.tm_min = minute;
    parts.tm_isdst = -1;
    return std::chrono::system_clock::from_time_t(std::mktime(&parts));
}

}

TEST_CASE("cron expressions find the next matching minute") {
    const CronExpression everyFive("*/5 * * * *");
    CHECK(everyFive.next(local(2026, 3, 1, 10, 2)) == local(2026, 3, 1, 10, 5));
    const CronExpression daily("30 9 * * *");
    CHECK(daily.next(local(2026, 3, 1, 9, 30)) == local(2026, 3, 2, 9, 30));
    const CronExpression weekdays("0 8 * * 1-5");
    CHECK(weekdays.next(local(2026, 3, 6, 9, 0)) == local(2026, 3, 9, 8, 0));
    CHECK(CronExpression("@hourly").next(local(2026, 3, 1, 10, 0)) == local(2026, 3, 1, 11, 0));
    CHECK(CronExpression("0 0 1,15 * *").next(local(2026, 3, 2, 0, 0)) == local(2026, 3, 15, 0, 0));
    CHECK_THROWS_AS(CronExpression("61 * * * *"), std::invalid_argument);
    CHECK_THROWS_AS(CronExpression("* * *"), std::invalid_argument);
    CHECK_THROWS_AS(CronExpression("0 0 31 2 *").next(local(2026, 1, 1, 0, 0)), std::invalid_argument);
}

TEST_CASE("schedules describe themselves and step forward") {
    const auto interval = Schedule::every(std::chrono::minutes(5));
    const auto now = Time::now();
    CHECK(interval.first(now) == now);
    CHECK(interval.next(now) == now + std::chrono::minutes(5));
    CHECK(interval.describe() == "every 5 minutes");
    CHECK(Schedule::dailyAt(9, 30).describe() == "cron 30 9 * * *");
    CHECK_THROWS_AS(Schedule::every(std::chrono::seconds(0)), std::invalid_argument);
}

TEST_CASE("retry backoff doubles and is capped") {
    const RetryPolicy policy{5, std::chrono::seconds(10), std::chrono::seconds(60)};
    CHECK(policy.delayAfter(1) == std::chrono::seconds(10));
    CHECK(policy.delayAfter(2) == std::chrono::seconds(20));
    CHECK(policy.delayAfter(4) == std::chrono::seconds(60));
}

TEST_CASE("the worker runs queued jobs and retries failures") {
    auto store = std::make_shared<MemoryJobStore>();
    Registry registry;
    std::atomic<int> runs = 0;
    std::atomic<int> flaky = 0;
    registry.define("greet", [&](const JobContext& context) { runs += context.payload().value("times", 1); });
    registry.define("flaky", [&](const JobContext&) { if (++flaky < 2) { throw std::runtime_error("not yet"); } }, RetryPolicy{3, std::chrono::seconds(0), std::chrono::seconds(0)});
    registry.define("broken", [](const JobContext&) { throw std::runtime_error("always"); }, RetryPolicy{2, std::chrono::seconds(0), std::chrono::seconds(0)});
    Queue queue(store, registry);
    Worker worker(store, registry);
    queue.dispatch("greet", {{"times", 3}});
    queue.dispatch("flaky");
    queue.dispatch("broken");
    queue.dispatchIn(std::chrono::hours(1), "greet");
    while (worker.runNext()) {
    }
    CHECK(runs == 3);
    CHECK(flaky == 2);
    const auto counts = store->counts();
    CHECK(counts.at("done") == 2);
    CHECK(counts.at("failed") == 1);
    CHECK(counts.at("queued") == 1);
    CHECK(store->recent(1, "failed").front().error == "always");
    CHECK_THROWS_AS(queue.dispatch("missing"), std::invalid_argument);
}

TEST_CASE("recurring jobs are queued once per due time") {
    auto store = std::make_shared<MemoryJobStore>();
    Registry registry;
    registry.define("tick", [](const JobContext&) {});
    registry.schedule("tick", Schedule::every(std::chrono::minutes(1)));
    Worker first(store, registry);
    Worker second(store, registry);
    const auto now = Time::now();
    CHECK(first.tick(now) == 1);
    CHECK(second.tick(now) == 0);
    CHECK(second.tick(now + std::chrono::seconds(30)) == 0);
    CHECK(second.tick(now + std::chrono::seconds(61)) == 1);
    CHECK(store->counts().at("queued") == 2);
}

TEST_CASE("jobs left running by a stopped worker are requeued") {
    auto store = std::make_shared<MemoryJobStore>();
    store->push(PendingJob{"slow", nlohmann::json::object(), Time::now(), 2});
    REQUIRE(store->reserve("gone"));
    CHECK(store->recover(std::chrono::seconds(0)) == 1);
    CHECK(store->counts().at("queued") == 1);
}

TEST_CASE("a started worker processes jobs in the background") {
    auto store = std::make_shared<MemoryJobStore>();
    Registry registry;
    std::atomic<int> runs = 0;
    registry.define("count", [&](const JobContext&) { ++runs; });
    Queue queue(store, registry);
    Worker worker(store, registry, WorkerOptions{2, std::chrono::milliseconds(20)});
    queue.onDispatch([&worker] { worker.wake(); });
    worker.start();
    for (int index = 0; index < 5; ++index) {
        queue.dispatch("count");
    }
    for (int wait = 0; wait < 100 && runs < 5; ++wait) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    worker.stop();
    CHECK(runs == 5);
}

TEST_CASE("the MySQL job store claims each job once", "[mysql]") {
    if (std::getenv("DB_DATABASE") == nullptr || std::getenv("CPPONLY_TEST_MYSQL") == nullptr) {
        SKIP("Set CPPONLY_TEST_MYSQL and the DB_* variables to run against a real server");
    }
    auto database = only::db::Database::mysql(only::Config::fromMap({}));
    database->run("DROP TABLE IF EXISTS `cpponly_jobs`");
    database->run("DROP TABLE IF EXISTS `cpponly_job_schedules`");
    auto store = std::make_shared<only::db::MySqlJobStore>(database);
    store->createTables();
    Registry registry;
    std::atomic<int> runs = 0;
    registry.define("count", [&](const JobContext&) { ++runs; });
    registry.define("fail", [](const JobContext&) { throw std::runtime_error("nope"); }, RetryPolicy{1});
    registry.schedule("count", Schedule::every(std::chrono::hours(1)));
    Queue queue(store, registry);
    for (int index = 0; index < 20; ++index) {
        queue.dispatch("count", {{"index", index}});
    }
    queue.dispatch("fail");
    Worker first(store, registry);
    Worker second(store, registry);
    const auto now = Time::now();
    CHECK(first.tick(now) + second.tick(now) == 1);
    std::thread a([&] { while (first.runNext()) {} });
    std::thread b([&] { while (second.runNext()) {} });
    a.join();
    b.join();
    CHECK(runs == 21);
    CHECK(store->counts().at("failed") == 1);
    CHECK(store->recent(50).size() == 22);
    CHECK(store->schedules().size() == 1);
}
