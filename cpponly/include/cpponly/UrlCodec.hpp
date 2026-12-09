#pragma once

#include <string>
#include <string_view>
#include <unordered_map>

namespace only {

class UrlCodec {
public:
    static std::string decode(std::string_view value, bool plusAsSpace);
    static std::unordered_map<std::string, std::string> parseQuery(std::string_view query);

private:
    static int hexValue(char c);
};

}
