#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace only::uploads {

class CompletedUpload {
public:
    CompletedUpload(std::filesystem::path path, std::string filename, std::uint64_t size);
    ~CompletedUpload();
    CompletedUpload(const CompletedUpload&) = delete;
    CompletedUpload& operator=(const CompletedUpload&) = delete;
    CompletedUpload(CompletedUpload&& other) noexcept;
    CompletedUpload& operator=(CompletedUpload&& other) noexcept;

    const std::filesystem::path& path() const;
    const std::string& filename() const;
    std::uint64_t size() const;
    void moveTo(const std::filesystem::path& target);

private:
    void discard() noexcept;

    std::filesystem::path location;
    std::string name;
    std::uint64_t bytes = 0;
};

}
