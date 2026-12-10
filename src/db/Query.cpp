#include "cpponly/db/Query.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

#include "cpponly/db/Identifier.hpp"

namespace only::db {

Query::Query(std::string table) : table(Identifier::quote(table)) {}

Query& Query::select(std::vector<std::string> names) {
    columns.clear();
    for (const auto& name : names) {
        columns.push_back(Identifier::quote(name));
    }
    return *this;
}

Query& Query::where(const std::string& column, const std::string& op, Value value) {
    conditions.push_back(Condition{"AND", Identifier::quote(column) + " " + checkedOperator(op) + " ?", {std::move(value)}});
    return *this;
}

Query& Query::where(const std::string& column, Value value) {
    return where(column, "=", std::move(value));
}

Query& Query::orWhere(const std::string& column, const std::string& op, Value value) {
    conditions.push_back(Condition{"OR", Identifier::quote(column) + " " + checkedOperator(op) + " ?", {std::move(value)}});
    return *this;
}

Query& Query::whereIn(const std::string& column, std::vector<Value> values) {
    if (values.empty()) {
        conditions.push_back(Condition{"AND", "1 = 0", {}});
        return *this;
    }
    std::string marks;
    for (std::size_t i = 0; i < values.size(); ++i) {
        marks += i == 0 ? "?" : ", ?";
    }
    conditions.push_back(Condition{"AND", Identifier::quote(column) + " IN (" + marks + ")", std::move(values)});
    return *this;
}

Query& Query::whereNull(const std::string& column) {
    conditions.push_back(Condition{"AND", Identifier::quote(column) + " IS NULL", {}});
    return *this;
}

Query& Query::orderBy(const std::string& column, const std::string& direction) {
    std::string upper = direction;
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    if (upper != "ASC" && upper != "DESC") {
        throw std::invalid_argument("Order direction must be asc or desc");
    }
    orders.push_back(Identifier::quote(column) + " " + upper);
    return *this;
}

Query& Query::limit(std::int64_t count) {
    limitCount = std::max<std::int64_t>(0, count);
    return *this;
}

Query& Query::offset(std::int64_t count) {
    offsetCount = std::max<std::int64_t>(0, count);
    return *this;
}

std::pair<std::string, std::vector<Value>> Query::toSelect() const {
    std::vector<Value> params;
    std::string list;
    for (const auto& column : columns) {
        list += list.empty() ? column : ", " + column;
    }
    std::string sql = "SELECT " + (list.empty() ? std::string("*") : list) + " FROM " + table + whereClause(params);
    if (!orders.empty()) {
        std::string order;
        for (const auto& entry : orders) {
            order += order.empty() ? entry : ", " + entry;
        }
        sql += " ORDER BY " + order;
    }
    return {sql + tail(), params};
}

std::pair<std::string, std::vector<Value>> Query::toCount() const {
    std::vector<Value> params;
    std::string sql = "SELECT COUNT(*) AS `aggregate` FROM " + table + whereClause(params);
    return {sql, params};
}

std::pair<std::string, std::vector<Value>> Query::toUpdate(const Row& values) const {
    if (values.empty()) {
        throw std::invalid_argument("Nothing to update");
    }
    std::vector<Value> params;
    std::string sets;
    for (const auto& [column, value] : values) {
        sets += (sets.empty() ? "" : ", ") + Identifier::quote(column) + " = ?";
        params.push_back(value);
    }
    std::string sql = "UPDATE " + table + " SET " + sets + whereClause(params);
    return {sql, params};
}

std::pair<std::string, std::vector<Value>> Query::toDelete() const {
    std::vector<Value> params;
    std::string sql = "DELETE FROM " + table + whereClause(params);
    return {sql, params};
}

std::pair<std::string, std::vector<Value>> Query::toInsert(const Row& values) const {
    if (values.empty()) {
        return {"INSERT INTO " + table + " () VALUES ()", {}};
    }
    std::vector<Value> params;
    std::string names;
    std::string marks;
    for (const auto& [column, value] : values) {
        names += (names.empty() ? "" : ", ") + Identifier::quote(column);
        marks += marks.empty() ? "?" : ", ?";
        params.push_back(value);
    }
    return {"INSERT INTO " + table + " (" + names + ") VALUES (" + marks + ")", params};
}

std::vector<Row> Query::get(Executor& executor) const {
    const auto [sql, params] = toSelect();
    return executor.run(sql, params).rows;
}

std::optional<Row> Query::first(Executor& executor) const {
    auto rows = get(executor);
    if (rows.empty()) {
        return std::nullopt;
    }
    return std::move(rows.front());
}

std::int64_t Query::count(Executor& executor) const {
    const auto [sql, params] = toCount();
    const auto result = executor.run(sql, params);
    if (result.rows.empty()) {
        return 0;
    }
    return Values::as<std::int64_t>(result.rows.front().at("aggregate"));
}

std::uint64_t Query::update(Executor& executor, const Row& values) const {
    const auto [sql, params] = toUpdate(values);
    return executor.run(sql, params).affectedRows;
}

std::uint64_t Query::remove(Executor& executor) const {
    const auto [sql, params] = toDelete();
    return executor.run(sql, params).affectedRows;
}

std::uint64_t Query::insert(Executor& executor, const Row& values) const {
    const auto [sql, params] = toInsert(values);
    return executor.run(sql, params).lastInsertId;
}

std::string Query::whereClause(std::vector<Value>& params) const {
    std::string sql;
    for (const auto& condition : conditions) {
        sql += sql.empty() ? " WHERE " + condition.sql : " " + condition.glue + " " + condition.sql;
        params.insert(params.end(), condition.params.begin(), condition.params.end());
    }
    return sql;
}

std::string Query::tail() const {
    std::string sql;
    if (limitCount) {
        sql += " LIMIT " + std::to_string(*limitCount);
    }
    if (offsetCount) {
        sql += (limitCount ? "" : " LIMIT 18446744073709551615") + std::string(" OFFSET ") + std::to_string(*offsetCount);
    }
    return sql;
}

std::string Query::checkedOperator(const std::string& op) {
    static const std::array<std::string, 9> allowed = {"=", "!=", "<>", "<", "<=", ">", ">=", "LIKE", "NOT LIKE"};
    std::string upper = op;
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    if (std::find(allowed.begin(), allowed.end(), upper) == allowed.end()) {
        throw std::invalid_argument("Unsupported SQL operator: " + op);
    }
    return upper;
}

}
