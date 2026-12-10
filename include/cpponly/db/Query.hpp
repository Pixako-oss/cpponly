#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "cpponly/db/Executor.hpp"

namespace only::db {

class Query {
public:
    explicit Query(std::string table);

    Query& select(std::vector<std::string> columns);
    Query& where(const std::string& column, const std::string& op, Value value);
    Query& where(const std::string& column, Value value);
    Query& orWhere(const std::string& column, const std::string& op, Value value);
    Query& whereIn(const std::string& column, std::vector<Value> values);
    Query& whereNull(const std::string& column);
    Query& orderBy(const std::string& column, const std::string& direction = "asc");
    Query& limit(std::int64_t count);
    Query& offset(std::int64_t count);

    std::pair<std::string, std::vector<Value>> toSelect() const;
    std::pair<std::string, std::vector<Value>> toCount() const;
    std::pair<std::string, std::vector<Value>> toUpdate(const Row& values) const;
    std::pair<std::string, std::vector<Value>> toDelete() const;
    std::pair<std::string, std::vector<Value>> toInsert(const Row& values) const;

    std::vector<Row> get(Executor& executor) const;
    std::optional<Row> first(Executor& executor) const;
    std::int64_t count(Executor& executor) const;
    std::uint64_t update(Executor& executor, const Row& values) const;
    std::uint64_t remove(Executor& executor) const;
    std::uint64_t insert(Executor& executor, const Row& values) const;

private:
    struct Condition {
        std::string glue;
        std::string sql;
        std::vector<Value> params;
    };

    std::string whereClause(std::vector<Value>& params) const;
    std::string tail() const;
    static std::string checkedOperator(const std::string& op);

    std::string table;
    std::vector<std::string> columns;
    std::vector<Condition> conditions;
    std::vector<std::string> orders;
    std::optional<std::int64_t> limitCount;
    std::optional<std::int64_t> offsetCount;
};

}
