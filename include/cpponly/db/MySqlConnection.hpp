#pragma once

#include <memory>
#include <string>

#include "cpponly/db/Connection.hpp"

namespace only::db {

struct MySqlOptions {
    std::string host = "127.0.0.1";
    unsigned short port = 3306;
    std::string database;
    std::string username;
    std::string password;
};

class MySqlConnection : public Connection {
public:
    explicit MySqlConnection(const MySqlOptions& options);
    ~MySqlConnection() override;

    Result run(const std::string& sql, const std::vector<Value>& params = {}) override;
    bool healthy() override;

private:
    struct Impl;

    Result execute(const std::string& sql, const std::vector<Value>& params);
    std::unique_ptr<Impl> impl;
};

}
