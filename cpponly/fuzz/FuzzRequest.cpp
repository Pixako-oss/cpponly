#include <cstddef>
#include <cstdint>
#include <string>

#include "cpponly/Request.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::string input(reinterpret_cast<const char*>(data), size);
    const auto split = input.find('\n');
    only::Request request("POST", input.substr(0, split));
    request.setHeader("Cookie", split == std::string::npos ? input : input.substr(split + 1));
    request.setHeader("Content-Type", "application/x-www-form-urlencoded");
    request.setBody(input);
    request.cookie("cpponly_session");
    request.input("_token");
    request.query("q");
    return 0;
}
