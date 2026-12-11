#include "cpponly/uploads/ChunkedUploads.hpp"

#include <algorithm>
#include <fstream>
#include <functional>

#include "cpponly/Bytes.hpp"
#include "cpponly/HttpError.hpp"
#include "cpponly/Random.hpp"
#include "cpponly/Validator.hpp"

namespace only::uploads {

nlohmann::json UploadProgress::toJson() const {
    return {{"id", id}, {"filename", filename}, {"size", size}, {"received", received}, {"chunk", chunk}, {"complete", received == size}};
}

ChunkedUploads::ChunkedUploads(std::filesystem::path directory, std::uint64_t maxBytes, std::uint64_t chunkBytes) : root(std::move(directory)), limit(maxBytes), chunk(chunkBytes) {
    std::filesystem::create_directories(root);
    std::filesystem::permissions(root, std::filesystem::perms::owner_all, std::filesystem::perm_options::replace);
}

UploadProgress ChunkedUploads::begin(const std::string& owner, const std::string& filename, std::uint64_t size) const {
    if (filename.empty() || filename.size() > 255) {
        throw ValidationError({{"file", {"The file name must be 1 to 255 characters."}}}, nlohmann::json::object());
    }
    if (size == 0 || size > limit) {
        throw ValidationError({{"file", {filename + " must be between 1 byte and " + Bytes::format(limit) + "."}}}, nlohmann::json::object());
    }
    const auto space = std::filesystem::space(root);
    if (space.available < size + 512 * 1024 * 1024) {
        throw ValidationError({{"file", {"There is not enough free disk space for " + filename + " (" + Bytes::format(size) + ")."}}}, nlohmann::json::object());
    }
    const auto id = Random::token(16);
    std::ofstream(part(id), std::ios::binary | std::ios::trunc).close();
    std::ofstream output(meta(id), std::ios::trunc);
    output << nlohmann::json{{"owner", owner}, {"filename", filename}, {"size", size}}.dump();
    if (!output) {
        throw std::runtime_error("Could not start an upload in " + root.string());
    }
    return progress(id, Ticket{owner, filename, size});
}

UploadProgress ChunkedUploads::status(const std::string& id, const std::string& owner) const {
    return progress(id, ticket(id, owner));
}

UploadProgress ChunkedUploads::append(const std::string& id, const std::string& owner, std::uint64_t offset, std::string_view data) const {
    std::lock_guard guard(lock(id));
    const auto current = ticket(id, owner);
    const auto received = std::filesystem::file_size(part(id));
    if (offset != received) {
        throw HttpError(409, "Expected offset " + std::to_string(received));
    }
    if (data.empty() || data.size() > chunk || received + data.size() > current.size) {
        throw HttpError(400, "Chunks must be 1 to " + std::to_string(chunk) + " bytes and stay within the file size");
    }
    std::ofstream output(part(id), std::ios::binary | std::ios::app);
    output.write(data.data(), static_cast<std::streamsize>(data.size()));
    output.flush();
    if (!output) {
        std::filesystem::resize_file(part(id), received);
        throw std::runtime_error("Could not write an upload chunk");
    }
    std::error_code ignored;
    std::filesystem::last_write_time(meta(id), std::filesystem::file_time_type::clock::now(), ignored);
    return progress(id, current);
}

CompletedUpload ChunkedUploads::take(const std::string& id, const std::string& owner) const {
    std::lock_guard guard(lock(id));
    const auto current = ticket(id, owner);
    if (std::filesystem::file_size(part(id)) != current.size) {
        throw ValidationError({{"file", {current.filename + " has not finished uploading."}}}, nlohmann::json::object());
    }
    std::filesystem::remove(meta(id));
    return CompletedUpload(part(id), current.filename, current.size);
}

void ChunkedUploads::cancel(const std::string& id, const std::string& owner) const {
    std::lock_guard guard(lock(id));
    ticket(id, owner);
    std::error_code ignored;
    std::filesystem::remove(meta(id), ignored);
    std::filesystem::remove(part(id), ignored);
}

std::size_t ChunkedUploads::prune(std::chrono::seconds maxAge) const {
    const auto cutoff = std::filesystem::file_time_type::clock::now() - maxAge;
    std::size_t removed = 0;
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        std::error_code ignored;
        if (entry.is_regular_file(ignored) && entry.last_write_time(ignored) < cutoff && std::filesystem::remove(entry.path(), ignored)) {
            ++removed;
        }
    }
    return removed;
}

std::uint64_t ChunkedUploads::maxBytes() const {
    return limit;
}

std::uint64_t ChunkedUploads::chunkBytes() const {
    return chunk;
}

const std::filesystem::path& ChunkedUploads::directory() const {
    return root;
}

ChunkedUploads::Ticket ChunkedUploads::ticket(const std::string& id, const std::string& owner) const {
    const auto valid = id.size() == 32 && std::all_of(id.begin(), id.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
    std::ifstream input(valid ? meta(id) : std::filesystem::path());
    const auto data = input ? nlohmann::json::parse(input, nullptr, false) : nlohmann::json();
    if (!data.is_object() || data.value("owner", "") != owner || !std::filesystem::exists(part(id))) {
        throw HttpError(404, "Upload not found");
    }
    return Ticket{owner, data.value("filename", ""), data.value("size", std::uint64_t{0})};
}

UploadProgress ChunkedUploads::progress(const std::string& id, const Ticket& ticket) const {
    return UploadProgress{id, ticket.filename, ticket.size, std::filesystem::file_size(part(id)), chunk};
}

std::filesystem::path ChunkedUploads::part(const std::string& id) const {
    return root / (id + ".part");
}

std::filesystem::path ChunkedUploads::meta(const std::string& id) const {
    return root / (id + ".json");
}

std::mutex& ChunkedUploads::lock(const std::string& id) const {
    return locks.at(std::hash<std::string>{}(id) % locks.size());
}

}
