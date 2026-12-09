#include "cpponly/RateLimitMiddleware.hpp"

namespace only {

RateLimitMiddleware::RateLimitMiddleware(std::size_t limit, std::chrono::seconds window, std::string name) : limit(limit), window(window), name(std::move(name)) {}

Response RateLimitMiddleware::handle(Request& request, const Next& next) {
    const auto now = std::chrono::steady_clock::now();
    const auto key = name + "|" + request.remoteAddress();
    std::size_t used = 0;
    std::chrono::seconds retry{0};
    {
        std::lock_guard lock(mutex);
        if (++calls % 1024 == 0) {
            std::erase_if(buckets, [&](const auto& entry) { return now - entry.second.start >= window; });
        }
        auto& bucket = buckets[key];
        if (bucket.count == 0 || now - bucket.start >= window) {
            bucket.start = now;
            bucket.count = 0;
        }
        used = ++bucket.count;
        retry = std::chrono::duration_cast<std::chrono::seconds>(window - (now - bucket.start));
    }
    if (used > limit) {
        Response response = request.wantsJson() ? Response::json({{"message", "Too many requests."}}, 429) : Response::text("Too Many Requests", 429);
        response.header("Retry-After", std::to_string(std::max<long long>(1, retry.count())));
        response.header("X-RateLimit-Limit", std::to_string(limit));
        response.header("X-RateLimit-Remaining", "0");
        return response;
    }
    Response response = next(request);
    response.header("X-RateLimit-Limit", std::to_string(limit));
    response.header("X-RateLimit-Remaining", std::to_string(limit - used));
    return response;
}

}
