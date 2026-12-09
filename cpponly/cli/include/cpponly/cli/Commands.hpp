#pragma once

#include <filesystem>

#include "cpponly/cli/Command.hpp"

namespace only::cli {

class NewCommand : public Command {
public:
    std::string name() const override;
    std::string usage() const override;
    int run(const std::vector<std::string>& args, std::ostream& out) override;
};

class SetupCommand : public Command {
public:
    std::string name() const override;
    std::string usage() const override;
    int run(const std::vector<std::string>& args, std::ostream& out) override;
};

class KeyCommand : public Command {
public:
    std::string name() const override;
    std::string usage() const override;
    int run(const std::vector<std::string>& args, std::ostream& out) override;
};

class BuildCommand : public Command {
public:
    std::string name() const override;
    std::string usage() const override;
    int run(const std::vector<std::string>& args, std::ostream& out) override;
    static int build(const std::filesystem::path& root, const std::string& preset, std::ostream& out);
};

class RunCommand : public Command {
public:
    std::string name() const override;
    std::string usage() const override;
    int run(const std::vector<std::string>& args, std::ostream& out) override;
};

class AddCommand : public Command {
public:
    std::string name() const override;
    std::string usage() const override;
    int run(const std::vector<std::string>& args, std::ostream& out) override;
    static bool addDependency(const std::filesystem::path& manifest, const std::string& package);
};

}
