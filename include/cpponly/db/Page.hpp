#pragma once

#include <algorithm>
#include <cstdint>
#include <nlohmann/json.hpp>
#include <vector>

namespace only::db {

template <class Item>
struct Page {
    std::vector<Item> items;
    std::int64_t total = 0;
    std::int64_t page = 1;
    std::int64_t perPage = 15;

    std::int64_t lastPage() const {
        return std::max<std::int64_t>(1, (total + perPage - 1) / perPage);
    }

    bool hasMore() const {
        return page < lastPage();
    }

    nlohmann::json toJson() const {
        auto list = nlohmann::json::array();
        for (const auto& item : items) {
            list.push_back(item.toJson());
        }
        return {{"data", list}, {"total", total}, {"page", page}, {"per_page", perPage}, {"last_page", lastPage()}, {"has_more", hasMore()}, {"prev_page", page > 1 ? nlohmann::json(page - 1) : nlohmann::json(nullptr)}, {"next_page", hasMore() ? nlohmann::json(page + 1) : nlohmann::json(nullptr)}};
    }
};

}
