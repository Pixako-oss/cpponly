#pragma once

#include <string>
#include <string_view>

namespace only::cli {

class CssMinifier {
public:
    static std::string minify(std::string_view source);

private:
    static bool tight(char c);
};

}
