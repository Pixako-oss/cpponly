#pragma once

#include <cstddef>
#include <chrono>
#include <memory>

#include "cpponly/Server.hpp"

namespace only {

class BeastServer : public Server {
public:
    explicit BeastServer(ServerLimits limits = {}, std::size_t threads = 0, std::size_t workers = 0, std::chrono::seconds grace = std::chrono::seconds(10));
    ~BeastServer() override;

    void start(const std::string& host, unsigned short port, Handler handler) override;
    void wait() override;
    void stop() override;
    unsigned short port() const override;
    void onShutdown(std::function<void()> hook) override;
    void shutdown() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

}
