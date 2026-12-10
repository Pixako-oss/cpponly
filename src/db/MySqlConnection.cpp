#include "cpponly/db/MySqlConnection.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/mysql.hpp>
#include <cstdlib>
#include <format>
#include <limits>
#include <stdexcept>
#include <unordered_map>

namespace only::db {

namespace mysql = boost::mysql;
namespace asio = boost::asio;

namespace {

std::string describe(const mysql::error_with_diagnostics& error) {
    const auto server = error.get_diagnostics().server_message();
    return server.empty() ? error.code().message() : std::string(server);
}

Value toValue(mysql::field_view field) {
    switch (field.kind()) {
        case mysql::field_kind::null:
            return nullptr;
        case mysql::field_kind::int64:
            return field.get_int64();
        case mysql::field_kind::uint64:
            return field.get_uint64() <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ? Value(static_cast<std::int64_t>(field.get_uint64())) : Value(std::to_string(field.get_uint64()));
        case mysql::field_kind::float_:
            return static_cast<double>(field.get_float());
        case mysql::field_kind::double_:
            return field.get_double();
        case mysql::field_kind::string:
            return std::string(field.get_string());
        case mysql::field_kind::blob:
            return std::string(reinterpret_cast<const char*>(field.get_blob().data()), field.get_blob().size());
        case mysql::field_kind::date: {
            const auto date = field.get_date();
            return std::format("{:04}-{:02}-{:02}", date.year(), date.month(), date.day());
        }
        case mysql::field_kind::datetime: {
            const auto time = field.get_datetime();
            return std::format("{:04}-{:02}-{:02} {:02}:{:02}:{:02}", time.year(), time.month(), time.day(), time.hour(), time.minute(), time.second());
        }
        case mysql::field_kind::time: {
            const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(field.get_time()).count();
            return std::format("{}{:02}:{:02}:{:02}", seconds < 0 ? "-" : "", std::abs(seconds) / 3600, std::abs(seconds) / 60 % 60, std::abs(seconds) % 60);
        }
    }
    return nullptr;
}

mysql::field toField(const Value& value) {
    if (const auto* number = std::get_if<std::int64_t>(&value)) {
        return mysql::field(*number);
    }
    if (const auto* real = std::get_if<double>(&value)) {
        return mysql::field(*real);
    }
    if (const auto* text = std::get_if<std::string>(&value)) {
        return mysql::field(*text);
    }
    return mysql::field();
}

Result toResult(const mysql::results& results) {
    Result result;
    result.affectedRows = results.affected_rows();
    result.lastInsertId = results.last_insert_id();
    const auto meta = results.meta();
    for (const auto row : results.rows()) {
        Row mapped;
        for (std::size_t i = 0; i < row.size(); ++i) {
            mapped[std::string(meta[i].column_name())] = toValue(row.at(i));
        }
        result.rows.push_back(std::move(mapped));
    }
    return result;
}

}

struct MySqlConnection::Impl {
    static constexpr std::size_t statementLimit = 256;

    asio::io_context io;
    mysql::tcp_connection connection{io.get_executor()};
    std::unordered_map<std::string, mysql::statement> statements;

    mysql::statement prepared(const std::string& sql) {
        if (const auto found = statements.find(sql); found != statements.end()) {
            return found->second;
        }
        if (statements.size() >= statementLimit) {
            closeAll();
        }
        auto statement = connection.prepare_statement(sql);
        statements.emplace(sql, statement);
        return statement;
    }

    void discard(const std::string& sql) {
        const auto found = statements.find(sql);
        if (found == statements.end()) {
            return;
        }
        boost::system::error_code ignored;
        mysql::diagnostics diagnostics;
        connection.close_statement(found->second, ignored, diagnostics);
        statements.erase(found);
    }

    void closeAll() {
        for (auto& [sql, statement] : statements) {
            boost::system::error_code ignored;
            mysql::diagnostics diagnostics;
            connection.close_statement(statement, ignored, diagnostics);
        }
        statements.clear();
    }
};

MySqlConnection::MySqlConnection(const MySqlOptions& options) : impl(std::make_unique<Impl>()) {
    asio::ip::tcp::resolver resolver(impl->io.get_executor());
    const auto endpoints = resolver.resolve(options.host, std::to_string(options.port));
    mysql::handshake_params params(options.username, options.password, options.database);
    impl->connection.set_meta_mode(mysql::metadata_mode::full);
    try {
        impl->connection.connect(*endpoints.begin(), params);
    } catch (const mysql::error_with_diagnostics& error) {
        throw std::runtime_error(std::format("MySQL login as {} to {}:{}, database {}, with {} password failed: {}", options.username, options.host, options.port, options.database, options.password.empty() ? "an empty" : "a", describe(error)));
    }
}

MySqlConnection::~MySqlConnection() {
    impl->closeAll();
    boost::system::error_code ignored;
    mysql::diagnostics diagnostics;
    impl->connection.close(ignored, diagnostics);
}

Result MySqlConnection::run(const std::string& sql, const std::vector<Value>& params) {
    try {
        return execute(sql, params);
    } catch (const mysql::error_with_diagnostics& error) {
        throw std::runtime_error("MySQL query failed: " + describe(error));
    }
}

Result MySqlConnection::execute(const std::string& sql, const std::vector<Value>& params) {
    mysql::results results;
    if (params.empty()) {
        impl->connection.execute(sql, results);
        return toResult(results);
    }
    auto statement = impl->prepared(sql);
    std::vector<mysql::field> fields;
    fields.reserve(params.size());
    for (const auto& value : params) {
        fields.push_back(toField(value));
    }
    std::vector<mysql::field_view> views(fields.begin(), fields.end());
    try {
        impl->connection.execute(statement.bind(views.begin(), views.end()), results);
    } catch (...) {
        impl->discard(sql);
        throw;
    }
    return toResult(results);
}

bool MySqlConnection::healthy() {
    boost::system::error_code error;
    mysql::diagnostics diagnostics;
    impl->connection.ping(error, diagnostics);
    return !error;
}

}
