#pragma once

#include <atomic>
#include <cstdint>

namespace website {

class ClickCounter {
public:
    std::int64_t increment() {
        return ++clicks;
    }

    std::int64_t value() const {
        return clicks.load();
    }

private:
    std::atomic<std::int64_t> clicks = 0;
};

}
