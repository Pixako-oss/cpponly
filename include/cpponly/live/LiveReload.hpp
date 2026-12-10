#pragma once

#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <thread>
#include <vector>

#include "cpponly/live/Broadcaster.hpp"

namespace only::live {

class LiveReload {
public:
    LiveReload(Broadcaster& broadcaster, std::vector<std::filesystem::path> directories, std::chrono::milliseconds interval = std::chrono::milliseconds(500));
    LiveReload(const LiveReload&) = delete;
    LiveReload& operator=(const LiveReload&) = delete;
    ~LiveReload();

    static std::size_t fingerprint(const std::vector<std::filesystem::path>& directories);

private:
    void watch();

    Broadcaster& broadcaster;
    std::vector<std::filesystem::path> directories;
    std::chrono::milliseconds interval;
    std::mutex mutex;
    std::condition_variable wakeup;
    bool stopping = false;
    std::thread worker;
};

}
