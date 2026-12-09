#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace only::cli {

struct AssetReport {
    std::size_t files = 0;
    std::size_t bytesIn = 0;
    std::size_t bytesOut = 0;
};

class AssetBuilder {
public:
    AssetBuilder(std::filesystem::path source, std::filesystem::path output);

    AssetReport build() const;
    static std::string hash(std::string_view content);

private:
    static std::string read(const std::filesystem::path& file);

    std::filesystem::path source;
    std::filesystem::path output;
};

}
