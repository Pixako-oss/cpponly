#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "cpponly/Request.hpp"
#include "cpponly/Response.hpp"
#include "cpponly/live/EventStream.hpp"

namespace only::live {

class Broadcaster {
public:
    Response subscribe(const Request& request);
    std::shared_ptr<EventStream> open(const std::vector<std::string>& channels);
    void publish(const std::string& channel, const std::string& event, const std::string& data);
    void patch(const std::string& channel, const std::string& target, const std::string& html);
    void refresh(const std::string& channel, const std::string& target);
    void reload();
    void closeAll();
    std::size_t subscribers(const std::string& channel);
    void setStreamLimit(std::size_t limit);
    static bool isChannelName(const std::string& name);
    static const std::string& clientScript();

private:
    std::shared_ptr<EventStream> attach(const std::vector<std::string>& names, bool limited);

    std::size_t streamLimit = 1000;
    std::vector<std::weak_ptr<EventStream>> streams;
    std::mutex mutex;
    std::unordered_map<std::string, std::vector<std::weak_ptr<EventStream>>> channels;
};

}
