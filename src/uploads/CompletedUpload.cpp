#include "cpponly/uploads/CompletedUpload.hpp"

#include <utility>

namespace only::uploads {

CompletedUpload::CompletedUpload(std::filesystem::path path, std::string filename, std::uint64_t size) : location(std::move(path)), name(std::move(filename)), bytes(size) {}

CompletedUpload::~CompletedUpload() {
    discard();
}

CompletedUpload::CompletedUpload(CompletedUpload&& other) noexcept : location(std::exchange(other.location, {})), name(std::move(other.name)), bytes(other.bytes) {}

CompletedUpload& CompletedUpload::operator=(CompletedUpload&& other) noexcept {
    if (this != &other) {
        discard();
        location = std::exchange(other.location, {});
        name = std::move(other.name);
        bytes = other.bytes;
    }
    return *this;
}

const std::filesystem::path& CompletedUpload::path() const {
    return location;
}

const std::string& CompletedUpload::filename() const {
    return name;
}

std::uint64_t CompletedUpload::size() const {
    return bytes;
}

void CompletedUpload::moveTo(const std::filesystem::path& target) {
    std::error_code error;
    std::filesystem::rename(location, target, error);
    if (error) {
        std::filesystem::copy_file(location, target, std::filesystem::copy_options::overwrite_existing);
        std::filesystem::remove(location, error);
    }
    location.clear();
}

void CompletedUpload::discard() noexcept {
    if (!location.empty()) {
        std::error_code ignored;
        std::filesystem::remove(location, ignored);
        location.clear();
    }
}

}
