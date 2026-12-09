#pragma once

#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace only::live {

class EventStream {
public:
    explicit EventStream(std::size_t maxQueued = 1000);

    void push(const std::string& event, const std::string& data);
    std::vector<std::string> drain();
    void close();
    bool closed();
    void onWake(std::function<void()> callback);

private:
    void wake(std::unique_lock<std::mutex>& lock);

    std::mutex mutex;
    std::deque<std::string> frames;
    std::function<void()> waker;
    std::size_t maxQueued;
    bool isClosed = false;
};

}
