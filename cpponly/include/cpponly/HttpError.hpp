#pragma once

#include <stdexcept>
#include <string>

namespace only {

class HttpError : public std::runtime_error {
public:
    HttpError(int status, const std::string& message) : std::runtime_error(message), code(status) {}

    int status() const {
        return code;
    }

private:
    int code;
};

}
