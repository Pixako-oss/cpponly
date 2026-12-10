#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <string>

#include "cpponly/Handler.hpp"

namespace only {

struct ServerLimits {
    std::size_t bodyBytes = 1024 * 1024;
    std::size_t headerBytes = 8 * 1024;
    std::chrono::seconds timeout{30};
};

class Server {
public:
    virtual ~Server() = default;
    virtual void start(const std::string& host, unsigned short port, Handler handler) = 0;
    virtual void wait() = 0;
    virtual void stop() = 0;
    virtual unsigned short port() const = 0;
    virtual void onShutdown(std::function<void()> hook) = 0;
    virtual void shutdown() = 0;
};

}
