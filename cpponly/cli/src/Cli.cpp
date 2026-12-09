#include "cpponly/cli/Cli.hpp"

#include <exception>

#include "cpponly/cli/Commands.hpp"

namespace only::cli {

Cli& Cli::add(std::unique_ptr<Command> command) {
    commands.push_back(std::move(command));
    return *this;
}

int Cli::run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    if (args.empty() || args.front() == "help" || args.front() == "--help") {
        printUsage(out);
        return args.empty() ? 1 : 0;
    }
    for (const auto& command : commands) {
        if (command->name() == args.front()) {
            try {
                return command->run(std::vector<std::string>(args.begin() + 1, args.end()), out);
            } catch (const std::exception& error) {
                err << "only " << command->name() << ": " << error.what() << "\n";
                return 1;
            }
        }
    }
    err << "Unknown command: " << args.front() << "\n";
    printUsage(err);
    return 1;
}

Cli Cli::standard() {
    Cli cli;
    cli.add(std::make_unique<NewCommand>()).add(std::make_unique<SetupCommand>()).add(std::make_unique<KeyCommand>()).add(std::make_unique<BuildCommand>()).add(std::make_unique<RunCommand>()).add(std::make_unique<AddCommand>()).add(std::make_unique<AssetsCommand>()).add(std::make_unique<MigrateCommand>());
    return cli;
}

void Cli::printUsage(std::ostream& out) const {
    out << "Usage: only <command> [arguments]\n\nCommands:\n";
    for (const auto& command : commands) {
        out << "  " << command->usage() << "\n";
    }
}

}
