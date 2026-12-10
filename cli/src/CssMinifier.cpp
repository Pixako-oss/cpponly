#include "cpponly/cli/CssMinifier.hpp"

#include <cctype>

namespace only::cli {

std::string CssMinifier::minify(std::string_view source) {
    std::string output;
    output.reserve(source.size());
    bool pendingSpace = false;
    for (std::size_t i = 0; i < source.size(); ++i) {
        const char c = source[i];
        if (c == '/' && i + 1 < source.size() && source[i + 1] == '*') {
            const auto end = source.find("*/", i + 2);
            const bool keep = i + 2 < source.size() && source[i + 2] == '!';
            const auto stop = end == std::string_view::npos ? source.size() : end + 2;
            if (keep) {
                output.append(source.substr(i, stop - i));
            }
            i = stop - 1;
            continue;
        }
        if (c == '"' || c == '\'') {
            if (pendingSpace && !output.empty() && !tight(output.back())) {
                output.push_back(' ');
            }
            pendingSpace = false;
            std::size_t j = i + 1;
            while (j < source.size() && source[j] != c) {
                j += source[j] == '\\' ? 2 : 1;
            }
            output.append(source.substr(i, std::min(j + 1, source.size()) - i));
            i = j;
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(c))) {
            pendingSpace = true;
            continue;
        }
        if (pendingSpace && !output.empty() && !tight(output.back()) && !tight(c)) {
            output.push_back(' ');
        }
        pendingSpace = false;
        if (c == '}' && !output.empty() && output.back() == ';') {
            output.pop_back();
        }
        output.push_back(c);
        if (output.size() >= 4 && output.compare(output.size() - 4, 4, "url(") == 0) {
            std::size_t j = i + 1;
            while (j < source.size() && std::isspace(static_cast<unsigned char>(source[j]))) {
                ++j;
            }
            if (j < source.size() && source[j] != '"' && source[j] != '\'') {
                const auto close = source.find(')', j);
                const auto stop = close == std::string_view::npos ? source.size() : close;
                output.append(source.substr(j, stop - j));
                i = stop - 1;
            }
        }
    }
    while (!output.empty() && output.back() == ';') {
        output.pop_back();
    }
    return output;
}

bool CssMinifier::tight(char c) {
    return c == '{' || c == '}' || c == ';' || c == ',' || c == '>';
}

}
