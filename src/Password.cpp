#include "cpponly/Password.hpp"

#include <array>
#include <cstdint>
#include <openssl/evp.h>
#include <stdexcept>
#include <vector>

#include "cpponly/Random.hpp"
#include "cpponly/Signer.hpp"

namespace only {

namespace {

std::vector<std::string> split(const std::string& value) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    for (;;) {
        const auto end = value.find('$', start);
        parts.push_back(value.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) {
            return parts;
        }
        start = end + 1;
    }
}

}

std::string Password::hash(const std::string& password, PasswordCost cost) {
    const auto salt = Random::token(16);
    return "scrypt$" + std::to_string(cost.logN) + "$" + std::to_string(cost.r) + "$" + std::to_string(cost.p) + "$" + salt + "$" + derive(password, salt, cost);
}

bool Password::verify(const std::string& password, const std::string& stored) {
    PasswordCost cost;
    std::string salt;
    std::string digest;
    if (!parse(stored, cost, salt, digest)) {
        return false;
    }
    return Signer::equals(derive(password, salt, cost), digest);
}

bool Password::check(const std::string& password, const std::optional<std::string>& stored) {
    if (stored) {
        return verify(password, *stored);
    }
    static const std::string decoy = hash(Random::token(16));
    verify(password, decoy);
    return false;
}

bool Password::needsRehash(const std::string& stored, PasswordCost cost) {
    PasswordCost current;
    std::string salt;
    std::string digest;
    return !parse(stored, current, salt, digest) || current.logN < cost.logN || current.r < cost.r || current.p < cost.p;
}

std::string Password::derive(const std::string& password, const std::string& salt, PasswordCost cost) {
    std::array<unsigned char, 32> key{};
    const std::uint64_t n = std::uint64_t{1} << cost.logN;
    const std::uint64_t memory = 128ULL * static_cast<std::uint64_t>(cost.r) * (n + static_cast<std::uint64_t>(cost.p) + 2) + (16ULL << 20);
    if (EVP_PBE_scrypt(password.data(), password.size(), reinterpret_cast<const unsigned char*>(salt.data()), salt.size(), n, static_cast<std::uint64_t>(cost.r), static_cast<std::uint64_t>(cost.p), memory, key.data(), key.size()) != 1) {
        throw std::runtime_error("scrypt failed");
    }
    static constexpr char hex[] = "0123456789abcdef";
    std::string result;
    for (const unsigned char byte : key) {
        result.push_back(hex[byte >> 4]);
        result.push_back(hex[byte & 0x0f]);
    }
    return result;
}

bool Password::parse(const std::string& stored, PasswordCost& cost, std::string& salt, std::string& digest) {
    const auto parts = split(stored);
    if (parts.size() != 6 || parts.at(0) != "scrypt") {
        return false;
    }
    try {
        cost.logN = std::stoi(parts.at(1));
        cost.r = std::stoi(parts.at(2));
        cost.p = std::stoi(parts.at(3));
    } catch (const std::exception&) {
        return false;
    }
    if (cost.logN < 1 || cost.logN > 22 || cost.r < 1 || cost.r > 32 || cost.p < 1 || cost.p > 16) {
        return false;
    }
    salt = parts.at(4);
    digest = parts.at(5);
    return !salt.empty() && digest.size() == 64;
}

}
