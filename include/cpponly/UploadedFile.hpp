#pragma once

#include <filesystem>
#include <string>

namespace only {

class UploadedFile {
public:
    UploadedFile(std::string field, std::string filename, std::string contentType, std::string content);

    const std::string& field() const;
    const std::string& filename() const;
    const std::string& contentType() const;
    const std::string& content() const;
    std::size_t size() const;
    std::string extension() const;
    std::filesystem::path store(const std::filesystem::path& directory) const;

private:
    std::string fieldName;
    std::string originalName;
    std::string type;
    std::string data;
};

}
