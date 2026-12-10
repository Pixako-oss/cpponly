#pragma once

#include <chrono>
#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>

#include "cpponly/Middleware.hpp"

namespace only {

class RateLimitMiddleware : public Middleware {
public:
    RateLimitMiddleware(std::size_t limit, std::chrono::seconds window, std::string name = "default");

    Response handle(Request& request, const Next& next) override;

private:
    struct Bucket {
        std::chrono::steady_clock::time_point start;
        std::size_t count = 0;
    };

    std::size_t limit;
    std::chrono::seconds window;
    std::string name;
    std::mutex mutex;
    std::unordered_map<std::string, Bucket> buckets;
    std::size_t calls = 0;
};

}
