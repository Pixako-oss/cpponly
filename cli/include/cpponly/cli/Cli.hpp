#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "cpponly/cli/Command.hpp"

namespace only::cli {

class Cli {
public:
    Cli& add(std::unique_ptr<Command> command);
    int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);
    static Cli standard();

private:
    void printUsage(std::ostream& out) const;

    std::vector<std::unique_ptr<Command>> commands;
};

}
