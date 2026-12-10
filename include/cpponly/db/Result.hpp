#pragma once

#include <cstdint>
#include <vector>

#include "cpponly/db/Value.hpp"

namespace only::db {

struct Result {
    std::vector<Row> rows;
    std::uint64_t affectedRows = 0;
    std::uint64_t lastInsertId = 0;
};

}
