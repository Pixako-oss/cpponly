#include <cstddef>
#include <cstdint>
#include <string_view>

#include "cpponly/DotEnv.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    only::DotEnv::parse(std::string_view(reinterpret_cast<const char*>(data), size));
    return 0;
}
