#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace only {

class Signer {
public:
    explicit Signer(std::string key);

    std::string sign(std::string_view value) const;
    std::optional<std::string> verify(std::string_view signedValue) const;
    static bool equals(std::string_view left, std::string_view right);

private:
    std::string mac(std::string_view value) const;

    std::string secret;
};

}
