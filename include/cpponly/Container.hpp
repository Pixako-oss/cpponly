#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <unordered_map>

namespace only {

class Container {
public:
    template <class T>
    Container& singleton(std::function<std::shared_ptr<T>(Container&)> factory) {
        std::lock_guard lock(mutex);
        entries[std::type_index(typeid(T))] = Entry{nullptr, [factory](Container& container) { return std::static_pointer_cast<void>(factory(container)); }};
        return *this;
    }

    template <class T>
    Container& instance(std::shared_ptr<T> value) {
        std::lock_guard lock(mutex);
        entries[std::type_index(typeid(T))] = Entry{std::static_pointer_cast<void>(std::move(value)), nullptr};
        return *this;
    }

    template <class T>
    std::shared_ptr<T> get() {
        std::lock_guard lock(mutex);
        const auto found = entries.find(std::type_index(typeid(T)));
        if (found == entries.end()) {
            throw std::runtime_error(std::string("No service registered for ") + typeid(T).name());
        }
        if (!found->second.value) {
            found->second.value = found->second.factory(*this);
        }
        return std::static_pointer_cast<T>(found->second.value);
    }

    template <class T>
    bool has() {
        std::lock_guard lock(mutex);
        return entries.contains(std::type_index(typeid(T)));
    }

private:
    struct Entry {
        std::shared_ptr<void> value;
        std::function<std::shared_ptr<void>(Container&)> factory;
    };

    std::recursive_mutex mutex;
    std::unordered_map<std::type_index, Entry> entries;
};

}
