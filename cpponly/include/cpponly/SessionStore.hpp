#pragma once

#include <memory>
#include <string>

#include "cpponly/Session.hpp"

namespace only {

class SessionStore {
public:
    virtual ~SessionStore() = default;
    virtual std::unique_ptr<Session> load(const std::string& id) = 0;
    virtual void save(const Session& session) = 0;
    virtual void destroy(const std::string& id) = 0;
    virtual void touch(const Session& session) = 0;
};

}
