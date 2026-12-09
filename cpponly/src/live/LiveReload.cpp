#include "cpponly/live/LiveReload.hpp"

#include <functional>

namespace only::live {

LiveReload::LiveReload(Broadcaster& broadcaster, std::vector<std::filesystem::path> directories, std::chrono::milliseconds interval) : broadcaster(broadcaster), directories(std::move(directories)), interval(interval), worker([this] { watch(); }) {}

LiveReload::~LiveReload() {
    {
        std::lock_guard lock(mutex);
        stopping = true;
    }
    wakeup.notify_all();
    if (worker.joinable()) {
        worker.join();
    }
}

std::size_t LiveReload::fingerprint(const std::vector<std::filesystem::path>& directories) {
    std::size_t hash = 0;
    for (const auto& directory : directories) {
        std::error_code error;
        if (!std::filesystem::is_directory(directory, error)) {
            continue;
        }
        for (auto entry = std::filesystem::recursive_directory_iterator(directory, error); !error && entry != std::filesystem::recursive_directory_iterator(); entry.increment(error)) {
            if (!entry->is_regular_file(error)) {
                continue;
            }
            const auto time = entry->last_write_time(error).time_since_epoch().count();
            hash ^= std::hash<std::string>{}(entry->path().string()) + static_cast<std::size_t>(time) + 0x9e3779b97f4a7c15ULL + (hash << 6) + (hash >> 2);
        }
    }
    return hash;
}

void LiveReload::watch() {
    auto last = fingerprint(directories);
    for (;;) {
        {
            std::unique_lock lock(mutex);
            if (wakeup.wait_for(lock, interval, [this] { return stopping; })) {
                return;
            }
        }
        const auto current = fingerprint(directories);
        if (current != last) {
            last = current;
            broadcaster.reload();
        }
    }
}

}
