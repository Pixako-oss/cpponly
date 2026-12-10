#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace only::cli {

class Process {
public:
    static int run(const std::vector<std::string>& argv, const std::filesystem::path& directory = {});
};

}
