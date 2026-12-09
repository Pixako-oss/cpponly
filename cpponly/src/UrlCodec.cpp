#include "cpponly/UrlCodec.hpp"

namespace only {

std::string UrlCodec::decode(std::string_view value, bool plusAsSpace) {
    std::string result;
    result.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        const char c = value[i];
        if (c == '+' && plusAsSpace) {
            result.push_back(' ');
        } else if (c == '%' && i + 2 < value.size() && hexValue(value[i + 1]) >= 0 && hexValue(value[i + 2]) >= 0) {
            result.push_back(static_cast<char>(hexValue(value[i + 1]) * 16 + hexValue(value[i + 2])));
            i += 2;
        } else {
            result.push_back(c);
        }
    }
    return result;
}

std::unordered_map<std::string, std::string> UrlCodec::parseQuery(std::string_view query) {
    std::unordered_map<std::string, std::string> values;
    while (!query.empty()) {
        const auto amp = query.find('&');
        const std::string_view pair = query.substr(0, amp);
        if (!pair.empty()) {
            const auto equals = pair.find('=');
            std::string key = decode(pair.substr(0, equals), true);
            std::string value = equals == std::string_view::npos ? "" : decode(pair.substr(equals + 1), true);
            if (!key.empty()) {
                values.try_emplace(std::move(key), std::move(value));
            }
        }
        if (amp == std::string_view::npos) {
            break;
        }
        query.remove_prefix(amp + 1);
    }
    return values;
}

int UrlCodec::hexValue(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

}
