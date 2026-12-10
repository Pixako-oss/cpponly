#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "cpponly/UploadedFile.hpp"

namespace only {

struct MultipartData {
    std::unordered_map<std::string, std::string> fields;
    std::vector<UploadedFile> files;
};

class Multipart {
public:
    static std::optional<std::string> boundary(std::string_view contentType);
    static MultipartData parse(std::string_view body, std::string_view boundary);

private:
    static std::string parameter(std::string_view header, std::string_view name);
};

}
