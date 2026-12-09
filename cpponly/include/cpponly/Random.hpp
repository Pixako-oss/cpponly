#pragma once

#include <cstddef>
#include <string>

namespace only {

class Random {
public:
    static std::string token(std::size_t bytes = 32);
};

}
