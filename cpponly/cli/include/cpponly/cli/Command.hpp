#pragma once

#include <ostream>
#include <string>
#include <vector>

namespace only::cli {

class Command {
public:
    virtual ~Command() = default;
    virtual std::string name() const = 0;
    virtual std::string usage() const = 0;
    virtual int run(const std::vector<std::string>& args, std::ostream& out) = 0;
};

}
