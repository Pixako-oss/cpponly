#include <cstddef>
#include <cstdint>
#include <string_view>

#include "cpponly/UrlCodec.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::string_view input(reinterpret_cast<const char*>(data), size);
    only::UrlCodec::parseQuery(input);
    only::UrlCodec::decode(input, false);
    return 0;
}
