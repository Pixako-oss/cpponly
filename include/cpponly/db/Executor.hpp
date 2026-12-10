#pragma once

#include <string>
#include <vector>

#include "cpponly/db/Result.hpp"

namespace only::db {

class Executor {
public:
    virtual ~Executor() = default;
    virtual Result run(const std::string& sql, const std::vector<Value>& params = {}) = 0;
};

}
