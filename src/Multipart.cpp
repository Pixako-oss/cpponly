#include "cpponly/Multipart.hpp"

#include <algorithm>
#include <cctype>

namespace only {

namespace {

std::string lower(std::string_view value) {
    std::string result(value);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

std::string_view trim(std::string_view value) {
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
        value.remove_prefix(1);
    }
    while (!value.empty() && (value.back() == ' ' || value.back() == '\t' || value.back() == '\r')) {
        value.remove_suffix(1);
    }
    return value;
}

}

std::optional<std::string> Multipart::boundary(std::string_view contentType) {
    if (lower(contentType).rfind("multipart/form-data", 0) != 0) {
        return std::nullopt;
    }
    auto value = parameter(contentType, "boundary");
    if (value.empty() || value.size() > 200) {
        return std::nullopt;
    }
    return value;
}

MultipartData Multipart::parse(std::string_view body, std::string_view boundary) {
    MultipartData data;
    const std::string delimiter = "--" + std::string(boundary);
    auto position = body.find(delimiter);
    while (position != std::string_view::npos) {
        position += delimiter.size();
        if (body.substr(position, 2) == "--") {
            break;
        }
        if (body.substr(position, 2) == "\r\n") {
            position += 2;
        }
        const auto headersEnd = body.find("\r\n\r\n", position);
        if (headersEnd == std::string_view::npos) {
            break;
        }
        const auto next = body.find("\r\n" + delimiter, headersEnd + 4);
        if (next == std::string_view::npos) {
            break;
        }
        const auto headers = body.substr(position, headersEnd - position);
        const auto content = body.substr(headersEnd + 4, next - headersEnd - 4);
        std::string disposition;
        std::string type = "application/octet-stream";
        std::size_t lineStart = 0;
        while (lineStart < headers.size()) {
            const auto lineEnd = std::min(headers.find("\r\n", lineStart), headers.size());
            const auto line = headers.substr(lineStart, lineEnd - lineStart);
            const auto colon = line.find(':');
            if (colon != std::string_view::npos) {
                const auto name = lower(trim(line.substr(0, colon)));
                if (name == "content-disposition") {
                    disposition = std::string(trim(line.substr(colon + 1)));
                } else if (name == "content-type") {
                    type = std::string(trim(line.substr(colon + 1)));
                }
            }
            lineStart = lineEnd + 2;
        }
        const auto field = parameter(disposition, "name");
        if (!field.empty()) {
            if (disposition.find("filename=") != std::string::npos) {
                auto filename = parameter(disposition, "filename");
                const auto slash = filename.find_last_of("/\\");
                if (slash != std::string::npos) {
                    filename = filename.substr(slash + 1);
                }
                data.files.emplace_back(field, filename, type, std::string(content));
            } else {
                data.fields.try_emplace(field, std::string(content));
            }
        }
        position = next + 2;
    }
    return data;
}

std::string Multipart::parameter(std::string_view header, std::string_view name) {
    const auto lowered = lower(header);
    std::size_t search = 0;
    while (search < lowered.size()) {
        const auto found = lowered.find(std::string(name) + "=", search);
        if (found == std::string::npos) {
            return "";
        }
        const bool boundaryOk = found == 0 || lowered[found - 1] == ';' || lowered[found - 1] == ' ' || lowered[found - 1] == '\t';
        if (!boundaryOk) {
            search = found + 1;
            continue;
        }
        auto value = header.substr(found + name.size() + 1);
        if (!value.empty() && value.front() == '"') {
            const auto close = value.find('"', 1);
            return std::string(value.substr(1, close == std::string_view::npos ? std::string_view::npos : close - 1));
        }
        const auto end = value.find(';');
        return std::string(trim(value.substr(0, end)));
    }
    return "";
}

}
