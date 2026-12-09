#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Project.hpp"

namespace only::cli {

std::string KeyCommand::name() const {
    return "key";
}

std::string KeyCommand::usage() const {
    return "key                      Print a new random APP_KEY";
}

int KeyCommand::run(const std::vector<std::string>&, std::ostream& out) {
    out << Project::newKey() << "\n";
    return 0;
}

}
