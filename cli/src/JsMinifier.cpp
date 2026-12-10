#include "cpponly/cli/JsMinifier.hpp"

#include <array>
#include <cctype>
#include <vector>

namespace only::cli {

namespace {

std::size_t skipString(std::string_view source, std::size_t i, char quote) {
    std::size_t j = i + 1;
    while (j < source.size() && source[j] != quote && source[j] != '\n') {
        j += source[j] == '\\' ? 2 : 1;
    }
    return std::min(j, source.size() - 1);
}

std::size_t skipRegex(std::string_view source, std::size_t i) {
    std::size_t j = i + 1;
    bool inClass = false;
    while (j < source.size() && source[j] != '\n') {
        const char c = source[j];
        if (c == '\\') {
            j += 2;
            continue;
        }
        if (c == '[') {
            inClass = true;
        } else if (c == ']') {
            inClass = false;
        } else if (c == '/' && !inClass) {
            ++j;
            while (j < source.size() && std::isalpha(static_cast<unsigned char>(source[j]))) {
                ++j;
            }
            return j - 1;
        }
        ++j;
    }
    return std::min(j, source.size() - 1);
}

}

std::string JsMinifier::minify(std::string_view source) {
    std::string output;
    output.reserve(source.size());
    std::vector<int> templateDepth;
    int braces = 0;
    bool pendingSpace = false;
    bool pendingNewline = false;
    auto emitGap = [&](char next) {
        if (output.empty()) {
            pendingSpace = pendingNewline = false;
            return;
        }
        if (pendingNewline) {
            output.push_back('\n');
        } else if (pendingSpace && needsSpace(output.back(), next)) {
            output.push_back(' ');
        }
        pendingSpace = pendingNewline = false;
    };
    for (std::size_t i = 0; i < source.size(); ++i) {
        const char c = source[i];
        if (c == '\n' || c == '\r') {
            pendingNewline = !output.empty();
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\f' || c == '\v') {
            pendingSpace = true;
            continue;
        }
        if (c == '/' && i + 1 < source.size() && source[i + 1] == '/') {
            const auto end = source.find('\n', i);
            i = (end == std::string_view::npos ? source.size() : end) - 1;
            continue;
        }
        if (c == '/' && i + 1 < source.size() && source[i + 1] == '*') {
            const auto end = source.find("*/", i + 2);
            const auto stop = end == std::string_view::npos ? source.size() : end + 2;
            if (i + 2 < source.size() && source[i + 2] == '!') {
                emitGap(c);
                output.append(source.substr(i, stop - i));
                pendingNewline = true;
            } else if (source.substr(i, stop - i).find('\n') != std::string_view::npos) {
                pendingNewline = !output.empty();
            } else {
                pendingSpace = true;
            }
            i = stop - 1;
            continue;
        }
        if (c == '}' && !templateDepth.empty() && templateDepth.back() == braces) {
            templateDepth.pop_back();
            emitGap(c);
            output.push_back(c);
            std::size_t j = i + 1;
            while (j < source.size() && source[j] != '`' && !(source[j] == '$' && j + 1 < source.size() && source[j + 1] == '{')) {
                j += source[j] == '\\' ? 2 : 1;
            }
            j = std::min(j, source.size());
            output.append(source.substr(i + 1, j - i - 1));
            if (j < source.size() && source[j] == '$') {
                output.append("${");
                templateDepth.push_back(braces);
                i = j + 1;
            } else {
                if (j < source.size()) {
                    output.push_back('`');
                }
                i = j;
            }
            continue;
        }
        if (c == '`') {
            emitGap(c);
            std::size_t j = i + 1;
            while (j < source.size() && source[j] != '`' && !(source[j] == '$' && j + 1 < source.size() && source[j + 1] == '{')) {
                j += source[j] == '\\' ? 2 : 1;
            }
            j = std::min(j, source.size());
            output.append(source.substr(i, j - i));
            if (j < source.size() && source[j] == '$') {
                output.append("${");
                templateDepth.push_back(braces);
                i = j + 1;
            } else {
                if (j < source.size()) {
                    output.push_back('`');
                }
                i = j;
            }
            continue;
        }
        if (c == '"' || c == '\'') {
            emitGap(c);
            const auto end = skipString(source, i, c);
            output.append(source.substr(i, end - i + 1));
            i = end;
            continue;
        }
        if (c == '/' && regexAllowed(output)) {
            emitGap(c);
            const auto end = skipRegex(source, i);
            output.append(source.substr(i, end - i + 1));
            i = end;
            continue;
        }
        if (c == '{') {
            ++braces;
        } else if (c == '}') {
            --braces;
        }
        emitGap(c);
        output.push_back(c);
    }
    return output;
}

bool JsMinifier::isWord(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '$' || static_cast<unsigned char>(c) >= 0x80;
}

bool JsMinifier::regexAllowed(const std::string& output) {
    std::size_t end = output.size();
    while (end > 0 && std::isspace(static_cast<unsigned char>(output[end - 1]))) {
        --end;
    }
    if (end == 0) {
        return true;
    }
    const char last = output[end - 1];
    if (std::string_view("(,=:[!&|?{};+-*%<>~^").find(last) != std::string_view::npos) {
        return true;
    }
    if (!isWord(last)) {
        return false;
    }
    std::size_t start = end;
    while (start > 0 && isWord(output[start - 1])) {
        --start;
    }
    static const std::array<std::string_view, 13> keywords = {"return", "typeof", "case", "do", "else", "in", "of", "new", "delete", "void", "throw", "yield", "await"};
    const std::string_view word(output.data() + start, end - start);
    for (const auto keyword : keywords) {
        if (word == keyword) {
            return true;
        }
    }
    return false;
}

bool JsMinifier::needsSpace(char before, char after) {
    if (isWord(before) && isWord(after)) {
        return true;
    }
    if ((before == '+' || before == '-') && (after == '+' || after == '-')) {
        return true;
    }
    return before == '/' || after == '/';
}

}
