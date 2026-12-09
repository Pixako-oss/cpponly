#pragma once

#include <chrono>
#include <filesystem>
#include <thread>
#include <vector>

#include "cpponly/live/Broadcaster.hpp"

namespace only::live {

class LiveReload {
public:
    LiveReload(Broadcaster& broadcaster, std::vector<std::filesystem::path> directories, std::chrono::milliseconds interval = std::chrono::milliseconds(500));

    static std::size_t fingerprint(const std::vector<std::filesystem::path>& directories);

private:
    void watch(std::stop_token stop);

    Broadcaster& broadcaster;
    std::vector<std::filesystem::path> directories;
    std::chrono::milliseconds interval;
    std::jthread worker;
};

}
