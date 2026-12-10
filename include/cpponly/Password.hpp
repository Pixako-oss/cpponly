#pragma once

#include <optional>
#include <string>

namespace only {

struct PasswordCost {
    int logN = 16;
    int r = 8;
    int p = 2;
};

class Password {
public:
    static std::string hash(const std::string& password, PasswordCost cost = {});
    static bool verify(const std::string& password, const std::string& stored);
    static bool check(const std::string& password, const std::optional<std::string>& stored);
    static bool needsRehash(const std::string& stored, PasswordCost cost = {});

private:
    static std::string derive(const std::string& password, const std::string& salt, PasswordCost cost);
    static bool parse(const std::string& stored, PasswordCost& cost, std::string& salt, std::string& digest);
};

}
