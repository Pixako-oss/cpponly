#pragma once

#include <algorithm>
#include <chrono>
#include <format>
#include <nlohmann/json.hpp>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "cpponly/HttpError.hpp"
#include "cpponly/Request.hpp"
#include "cpponly/db/Database.hpp"
#include "cpponly/db/Query.hpp"

namespace only::db {

template <class Derived>
class ModelQuery {
public:
    ModelQuery(Executor& executor, std::string table) : executor(&executor), query(std::move(table)) {}

    ModelQuery& where(const std::string& column, const std::string& op, Value value) {
        query.where(column, op, std::move(value));
        return *this;
    }

    ModelQuery& where(const std::string& column, Value value) {
        query.where(column, std::move(value));
        return *this;
    }

    ModelQuery& orWhere(const std::string& column, const std::string& op, Value value) {
        query.orWhere(column, op, std::move(value));
        return *this;
    }

    ModelQuery& whereIn(const std::string& column, std::vector<Value> values) {
        query.whereIn(column, std::move(values));
        return *this;
    }

    ModelQuery& whereNull(const std::string& column) {
        query.whereNull(column);
        return *this;
    }

    ModelQuery& orderBy(const std::string& column, const std::string& direction = "asc") {
        query.orderBy(column, direction);
        return *this;
    }

    ModelQuery& latest(const std::string& column = "created_at") {
        query.orderBy(column, "desc");
        return *this;
    }

    ModelQuery& limit(std::int64_t count) {
        query.limit(count);
        return *this;
    }

    ModelQuery& offset(std::int64_t count) {
        query.offset(count);
        return *this;
    }

    std::vector<Derived> get() const {
        std::vector<Derived> models;
        for (auto& row : query.get(*executor)) {
            models.emplace_back(Derived::fromDatabase(std::move(row)));
        }
        return models;
    }

    std::optional<Derived> first() const {
        auto copy = query;
        auto row = copy.limit(1).first(*executor);
        if (!row) {
            return std::nullopt;
        }
        return Derived::fromDatabase(std::move(*row));
    }

    Derived firstOrFail() const {
        auto model = first();
        if (!model) {
            throw HttpError(404, "Not found in " + Derived::tableName());
        }
        return std::move(*model);
    }

    std::int64_t count() const {
        return query.count(*executor);
    }

    std::uint64_t update(const Row& values) const {
        return query.update(*executor, values);
    }

    std::uint64_t remove() const {
        return query.remove(*executor);
    }

    nlohmann::json toJson() const {
        auto list = nlohmann::json::array();
        for (const auto& model : get()) {
            list.push_back(model.toJson());
        }
        return list;
    }

private:
    Executor* executor;
    Query query;
};

template <class Derived>
class Model {
public:
    Model() = default;

    static Derived fromDatabase(Row row) {
        Derived model;
        model.values = std::move(row);
        model.persisted = true;
        return model;
    }

    static std::string tableName() {
        return std::string(Derived::table);
    }

    static std::string keyName() {
        if constexpr (requires { Derived::primaryKey; }) {
            return std::string(Derived::primaryKey);
        } else {
            return "id";
        }
    }

    static bool usesTimestamps() {
        if constexpr (requires { Derived::timestamps; }) {
            return Derived::timestamps;
        } else {
            return false;
        }
    }

    static const std::vector<std::string>& fillableColumns() {
        static const std::vector<std::string> none;
        if constexpr (requires { Derived::fillable; }) {
            return Derived::fillable;
        } else {
            return none;
        }
    }

    static const std::vector<std::string>& hiddenColumns() {
        static const std::vector<std::string> none;
        if constexpr (requires { Derived::hidden; }) {
            return Derived::hidden;
        } else {
            return none;
        }
    }

    static ModelQuery<Derived> query(Executor& executor = Database::instance()) {
        return ModelQuery<Derived>(executor, tableName());
    }

    static ModelQuery<Derived> where(const std::string& column, const std::string& op, Value value, Executor& executor = Database::instance()) {
        auto builder = query(executor);
        builder.where(column, op, std::move(value));
        return builder;
    }

    static ModelQuery<Derived> where(const std::string& column, Value value, Executor& executor = Database::instance()) {
        return where(column, "=", std::move(value), executor);
    }

    static std::vector<Derived> all(Executor& executor = Database::instance()) {
        return query(executor).get();
    }

    static std::optional<Derived> find(const Value& id, Executor& executor = Database::instance()) {
        return where(keyName(), id, executor).first();
    }

    static Derived findOrFail(const Value& id, Executor& executor = Database::instance()) {
        return where(keyName(), id, executor).firstOrFail();
    }

    static Derived create(const Row& values, Executor& executor = Database::instance()) {
        Derived model;
        for (const auto& [column, value] : values) {
            model.set(column, value);
        }
        model.save(executor);
        return model;
    }

    const Value& operator[](const std::string& column) const {
        static const Value null = nullptr;
        const auto found = values.find(column);
        return found == values.end() ? null : found->second;
    }

    template <class T>
    T get(const std::string& column) const {
        return Values::as<T>((*this)[column]);
    }

    template <class T>
    std::optional<T> optional(const std::string& column) const {
        const auto& value = (*this)[column];
        if (Values::isNull(value)) {
            return std::nullopt;
        }
        return Values::as<T>(value);
    }

    template <class T>
    Derived& set(const std::string& column, T&& value) {
        values[column] = Values::from(std::forward<T>(value));
        dirty.insert(column);
        return self();
    }

    Derived& fill(const Request& request) {
        for (const auto& column : fillableColumns()) {
            if (auto value = request.input(column)) {
                set(column, std::move(*value));
            }
        }
        return self();
    }

    Derived& fill(const nlohmann::json& data) {
        for (const auto& column : fillableColumns()) {
            if (data.contains(column)) {
                set(column, Values::fromJson(data.at(column)));
            }
        }
        return self();
    }

    bool exists() const {
        return persisted;
    }

    bool isDirty() const {
        return !dirty.empty();
    }

    const Row& attributes() const {
        return values;
    }

    Derived& save(Executor& executor = Database::instance()) {
        if (persisted && dirty.empty()) {
            return self();
        }
        if (usesTimestamps()) {
            const auto now = std::format("{:%F %T}", std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()));
            if (!persisted) {
                set("created_at", now);
            }
            set("updated_at", now);
        }
        Row changes;
        for (const auto& column : dirty) {
            changes[column] = values.at(column);
        }
        Query builder(tableName());
        if (persisted) {
            builder.where(keyName(), key()).update(executor, changes);
        } else {
            const auto id = builder.insert(executor, changes);
            if (!values.contains(keyName()) && id != 0) {
                values[keyName()] = static_cast<std::int64_t>(id);
            }
            persisted = true;
        }
        dirty.clear();
        return self();
    }

    bool remove(Executor& executor = Database::instance()) {
        if (!persisted) {
            return false;
        }
        const auto removed = Query(tableName()).where(keyName(), key()).remove(executor);
        persisted = false;
        return removed > 0;
    }

    Value key() const {
        return (*this)[keyName()];
    }

    nlohmann::json toJson() const {
        auto json = nlohmann::json::object();
        const auto& hidden = hiddenColumns();
        for (const auto& [column, value] : values) {
            if (std::find(hidden.begin(), hidden.end(), column) == hidden.end()) {
                json[column] = Values::toJson(value);
            }
        }
        return json;
    }

private:
    Derived& self() {
        return static_cast<Derived&>(*this);
    }

    Row values;
    std::set<std::string> dirty;
    bool persisted = false;
};

}
