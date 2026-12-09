#include "cpponly/Log.hpp"

#include <chrono>
#include <format>
#include <iostream>
#include <mutex>

namespace only {

void Log::info(std::string_view message) {
    write("INFO", message);
}

void Log::error(std::string_view message) {
    write("ERROR", message);
}

void Log::write(std::string_view level, std::string_view message) {
    static std::mutex mutex;
    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    std::lock_guard lock(mutex);
    std::clog << std::format("[{:%F %T}] {} {}", now, level, message) << std::endl;
}

}
