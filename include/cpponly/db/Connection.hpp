#pragma once

#include "cpponly/db/Executor.hpp"

namespace only::db {

class Connection : public Executor {
public:
    virtual bool healthy() = 0;
};

}
