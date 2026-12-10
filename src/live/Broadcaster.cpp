#include "cpponly/live/Broadcaster.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>

namespace only::live {

Response Broadcaster::subscribe(const Request& request) {
    std::vector<std::string> names = {"_system"};
    std::string list = request.query("channels").value_or("");
    std::size_t start = 0;
    while (start <= list.size() && !list.empty()) {
        const auto comma = list.find(',', start);
        const auto name = list.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        if (isChannelName(name) && name != "_system" && names.size() < 17) {
            names.push_back(name);
        }
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    auto stream = attach(names, true);
    if (!stream) {
        Response response = Response::text("Service Unavailable", 503);
        response.header("Retry-After", "5");
        return response;
    }
    stream->push("ready", "{}");
    return Response::eventStream(stream);
}

std::shared_ptr<EventStream> Broadcaster::open(const std::vector<std::string>& names) {
    return attach(names, false);
}

void Broadcaster::setStreamLimit(std::size_t limit) {
    std::lock_guard lock(mutex);
    streamLimit = limit;
}

std::shared_ptr<EventStream> Broadcaster::attach(const std::vector<std::string>& names, bool limited) {
    std::lock_guard lock(mutex);
    std::erase_if(streams, [](const auto& weak) { const auto stream = weak.lock(); return !stream || stream->closed(); });
    if (limited && streamLimit > 0 && streams.size() >= streamLimit) {
        return nullptr;
    }
    auto stream = std::make_shared<EventStream>();
    streams.push_back(stream);
    for (const auto& name : names) {
        auto& list = channels[name];
        std::erase_if(list, [](const auto& weak) { return weak.expired(); });
        list.push_back(stream);
    }
    return stream;
}

void Broadcaster::publish(const std::string& channel, const std::string& event, const std::string& data) {
    std::vector<std::shared_ptr<EventStream>> targets;
    {
        std::lock_guard lock(mutex);
        auto found = channels.find(channel);
        if (found == channels.end()) {
            return;
        }
        std::erase_if(found->second, [](const auto& weak) { return weak.expired(); });
        for (const auto& weak : found->second) {
            if (auto stream = weak.lock()) {
                targets.push_back(std::move(stream));
            }
        }
    }
    for (const auto& stream : targets) {
        stream->push(event, data);
    }
}

void Broadcaster::patch(const std::string& channel, const std::string& target, const std::string& html) {
    publish(channel, "patch", nlohmann::json{{"target", target}, {"html", html}}.dump());
}

void Broadcaster::refresh(const std::string& channel, const std::string& target) {
    publish(channel, "refresh", nlohmann::json{{"target", target}}.dump());
}

void Broadcaster::reload() {
    publish("_system", "reload", "{}");
}

std::size_t Broadcaster::subscribers(const std::string& channel) {
    std::lock_guard lock(mutex);
    const auto found = channels.find(channel);
    if (found == channels.end()) {
        return 0;
    }
    return static_cast<std::size_t>(std::count_if(found->second.begin(), found->second.end(), [](const auto& weak) { const auto stream = weak.lock(); return stream && !stream->closed(); }));
}

void Broadcaster::closeAll() {
    std::vector<std::shared_ptr<EventStream>> streams;
    {
        std::lock_guard lock(mutex);
        for (auto& [name, list] : channels) {
            for (const auto& weak : list) {
                if (auto stream = weak.lock()) {
                    streams.push_back(std::move(stream));
                }
            }
        }
        channels.clear();
        streams.clear();
    }
    for (const auto& stream : streams) {
        stream->close();
    }
}

bool Broadcaster::isChannelName(const std::string& name) {
    if (name.empty() || name.size() > 64) {
        return false;
    }
    for (const char c : name) {
        const bool allowed = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' || c == ':' || c == '-';
        if (!allowed) {
            return false;
        }
    }
    return true;
}

const std::string& Broadcaster::clientScript() {
    static const std::string script = R"JS((() => {
  const script = document.currentScript;
  const channels = script ? script.dataset.channels || "" : "";
  let source;
  const select = (target) => document.querySelectorAll('[data-live="' + CSS.escape(target) + '"]');
  const connect = () => {
    source = new EventSource("/_live" + (channels ? "?channels=" + encodeURIComponent(channels) : ""));
    source.addEventListener("patch", (event) => {
      const message = JSON.parse(event.data);
      select(message.target).forEach((element) => { element.innerHTML = message.html; });
      document.dispatchEvent(new CustomEvent("cpponly:patch", { detail: message }));
    });
    source.addEventListener("refresh", (event) => {
      const message = JSON.parse(event.data);
      select(message.target).forEach((element) => {
        if (!element.dataset.liveSrc) return;
        fetch(element.dataset.liveSrc, { headers: { "X-Live": "1" }, credentials: "same-origin" }).then((response) => response.text()).then((html) => { element.innerHTML = html; });
      });
    });
    source.addEventListener("reload", () => window.location.reload());
    source.onmessage = (event) => document.dispatchEvent(new CustomEvent("cpponly:message", { detail: event.data }));
  };
  connect();
  window.cpponlyLive = { get source() { return source; } };
})();
)JS";
    return script;
}

}
