#include "cpponly/Random.hpp"

#include <openssl/rand.h>
#include <stdexcept>
#include <vector>

namespace only {

std::string Random::token(std::size_t bytes) {
    std::vector<unsigned char> buffer(bytes);
    if (RAND_bytes(buffer.data(), static_cast<int>(buffer.size())) != 1) {
        throw std::runtime_error("Secure random generator failed");
    }
    static constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(bytes * 2);
    for (const unsigned char byte : buffer) {
        result.push_back(hex[byte >> 4]);
        result.push_back(hex[byte & 0x0f]);
    }
    return result;
}

}
