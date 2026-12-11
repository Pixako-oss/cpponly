#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace only {

class Bytes {
public:
    static std::uint64_t parse(std::string_view text);
    static std::string format(std::uint64_t bytes);
};

}
