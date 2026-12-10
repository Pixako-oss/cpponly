#include "cpponly/Log.hpp"

#include "cpponly/Clock.hpp"

#include <iostream>
#include <mutex>

namespace only {

void Log::info(std::string_view message) {
    write("INFO", message);
}

void Log::warning(std::string_view message) {
    write("WARNING", message);
}

void Log::error(std::string_view message) {
    write("ERROR", message);
}

void Log::write(std::string_view level, std::string_view message) {
    static std::mutex mutex;
    const auto now = Clock::utcTimestamp();
    std::lock_guard lock(mutex);
    std::clog << "[" << now << "] " << level << " " << message << std::endl;
}

}
