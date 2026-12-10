#include "cpponly/UploadedFile.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>

#include "cpponly/Random.hpp"

namespace only {

UploadedFile::UploadedFile(std::string field, std::string filename, std::string contentType, std::string content) : fieldName(std::move(field)), originalName(std::move(filename)), type(std::move(contentType)), data(std::move(content)) {}

const std::string& UploadedFile::field() const {
    return fieldName;
}

const std::string& UploadedFile::filename() const {
    return originalName;
}

const std::string& UploadedFile::contentType() const {
    return type;
}

const std::string& UploadedFile::content() const {
    return data;
}

std::size_t UploadedFile::size() const {
    return data.size();
}

std::string UploadedFile::extension() const {
    const auto dot = originalName.rfind('.');
    if (dot == std::string::npos || dot + 1 == originalName.size() || originalName.size() - dot > 11) {
        return "";
    }
    std::string result = originalName.substr(dot + 1);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const bool safe = std::all_of(result.begin(), result.end(), [](unsigned char c) { return std::isalnum(c) != 0; });
    return safe ? result : "";
}

std::filesystem::path UploadedFile::store(const std::filesystem::path& directory) const {
    std::filesystem::create_directories(directory);
    const auto suffix = extension();
    const auto target = directory / (Random::token(16) + (suffix.empty() ? "" : "." + suffix));
    std::ofstream output(target, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Could not write upload to " + target.string());
    }
    output.write(data.data(), static_cast<std::streamsize>(data.size()));
    return target;
}

}
