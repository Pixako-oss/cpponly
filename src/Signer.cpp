#include "cpponly/Signer.hpp"

#include <array>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <stdexcept>

namespace only {

Signer::Signer(std::string key) : secret(std::move(key)) {
    if (secret.size() < 32) {
        throw std::invalid_argument("Signing key must be at least 32 characters");
    }
}

std::string Signer::sign(std::string_view value) const {
    return std::string(value) + "." + mac(value);
}

std::optional<std::string> Signer::verify(std::string_view signedValue) const {
    const auto dot = signedValue.rfind('.');
    if (dot == std::string_view::npos) {
        return std::nullopt;
    }
    const auto value = signedValue.substr(0, dot);
    if (!equals(mac(value), signedValue.substr(dot + 1))) {
        return std::nullopt;
    }
    return std::string(value);
}

bool Signer::equals(std::string_view left, std::string_view right) {
    return left.size() == right.size() && CRYPTO_memcmp(left.data(), right.data(), left.size()) == 0;
}

std::string Signer::mac(std::string_view value) const {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int length = 0;
    HMAC(EVP_sha256(), secret.data(), static_cast<int>(secret.size()), reinterpret_cast<const unsigned char*>(value.data()), value.size(), digest.data(), &length);
    static constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(length * 2);
    for (unsigned int i = 0; i < length; ++i) {
        result.push_back(hex[digest.at(i) >> 4]);
        result.push_back(hex[digest.at(i) & 0x0f]);
    }
    return result;
}

}
