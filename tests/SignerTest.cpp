#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "cpponly/Random.hpp"
#include "cpponly/Signer.hpp"

TEST_CASE("signed values verify and tampered values do not") {
    const only::Signer signer(std::string(32, 'k'));
    const auto token = signer.sign("session-id");
    REQUIRE(signer.verify(token) == "session-id");
    auto tampered = token;
    tampered.front() = 'x';
    REQUIRE_FALSE(signer.verify(tampered).has_value());
    REQUIRE_FALSE(signer.verify("no-signature").has_value());
}

TEST_CASE("short signing keys are rejected") {
    REQUIRE_THROWS_AS(only::Signer("short"), std::invalid_argument);
}

TEST_CASE("random tokens are hex and unique") {
    const auto first = only::Random::token(16);
    REQUIRE(first.size() == 32);
    REQUIRE(first.find_first_not_of("0123456789abcdef") == std::string::npos);
    REQUIRE(first != only::Random::token(16));
}
