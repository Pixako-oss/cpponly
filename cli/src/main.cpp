#include <iostream>
#include <string>
#include <vector>

#include "cpponly/cli/Cli.hpp"

int main(int argc, char** argv) {
    return only::cli::Cli::standard().run(std::vector<std::string>(argv + 1, argv + argc), std::cout, std::cerr);
}
