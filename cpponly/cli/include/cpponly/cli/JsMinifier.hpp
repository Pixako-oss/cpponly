#pragma once

#include <string>
#include <string_view>

namespace only::cli {

class JsMinifier {
public:
    static std::string minify(std::string_view source);

private:
    static bool isWord(char c);
    static bool regexAllowed(const std::string& output);
    static bool needsSpace(char before, char after);
};

}
