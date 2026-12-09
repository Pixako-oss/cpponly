#include "cpponly/live/EventStream.hpp"

namespace only::live {

EventStream::EventStream(std::size_t maxQueued) : maxQueued(maxQueued) {}

void EventStream::push(const std::string& event, const std::string& data) {
    std::string frame = "event: " + event + "\n";
    std::size_t start = 0;
    for (;;) {
        const auto end = data.find('\n', start);
        frame += "data: " + data.substr(start, end == std::string::npos ? std::string::npos : end - start) + "\n";
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    frame += "\n";
    std::unique_lock lock(mutex);
    if (isClosed) {
        return;
    }
    if (frames.size() >= maxQueued) {
        isClosed = true;
    } else {
        frames.push_back(std::move(frame));
    }
    wake(lock);
}

std::vector<std::string> EventStream::drain() {
    std::lock_guard lock(mutex);
    std::vector<std::string> result(std::make_move_iterator(frames.begin()), std::make_move_iterator(frames.end()));
    frames.clear();
    return result;
}

void EventStream::close() {
    std::unique_lock lock(mutex);
    isClosed = true;
    wake(lock);
}

bool EventStream::closed() {
    std::lock_guard lock(mutex);
    return isClosed;
}

void EventStream::onWake(std::function<void()> callback) {
    std::unique_lock lock(mutex);
    waker = std::move(callback);
    if (!frames.empty() || isClosed) {
        wake(lock);
    }
}

void EventStream::wake(std::unique_lock<std::mutex>& lock) {
    auto callback = waker;
    lock.unlock();
    if (callback) {
        callback();
    }
}

}
