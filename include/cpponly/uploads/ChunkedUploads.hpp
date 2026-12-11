#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>

#include "cpponly/uploads/CompletedUpload.hpp"

namespace only::uploads {

struct UploadProgress {
    std::string id;
    std::string filename;
    std::uint64_t size = 0;
    std::uint64_t received = 0;
    std::uint64_t chunk = 0;

    nlohmann::json toJson() const;
};

class ChunkedUploads {
public:
    ChunkedUploads(std::filesystem::path directory, std::uint64_t maxBytes, std::uint64_t chunkBytes = 16 * 1024 * 1024);

    UploadProgress begin(const std::string& owner, const std::string& filename, std::uint64_t size) const;
    UploadProgress status(const std::string& id, const std::string& owner) const;
    UploadProgress append(const std::string& id, const std::string& owner, std::uint64_t offset, std::string_view data) const;
    CompletedUpload take(const std::string& id, const std::string& owner) const;
    void cancel(const std::string& id, const std::string& owner) const;
    std::size_t prune(std::chrono::seconds maxAge) const;
    std::uint64_t maxBytes() const;
    std::uint64_t chunkBytes() const;
    const std::filesystem::path& directory() const;

private:
    struct Ticket {
        std::string owner;
        std::string filename;
        std::uint64_t size = 0;
    };

    Ticket ticket(const std::string& id, const std::string& owner) const;
    UploadProgress progress(const std::string& id, const Ticket& ticket) const;
    std::filesystem::path part(const std::string& id) const;
    std::filesystem::path meta(const std::string& id) const;
    std::mutex& lock(const std::string& id) const;

    std::filesystem::path root;
    std::uint64_t limit;
    std::uint64_t chunk;
    mutable std::array<std::mutex, 32> locks;
};

}
