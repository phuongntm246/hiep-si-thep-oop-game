#pragma once

// Internal precondition helpers shared by core sources (not part of the public API).

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace game::core::detail {

inline int requireNonNegative(int value, const char* what) {
    if (value < 0) throw std::invalid_argument(std::string(what) + " must be >= 0");
    return value;
}

inline int requirePositive(int value, const char* what) {
    if (value <= 0) throw std::invalid_argument(std::string(what) + " must be > 0");
    return value;
}

template <class T>
const std::vector<std::unique_ptr<T>>& requireNoNulls(const std::vector<std::unique_ptr<T>>& items, const char* what) {
    for (const auto& item : items)
        if (!item) throw std::invalid_argument(std::string(what) + " contains a null element");
    return items;
}

template <class T>
const std::vector<std::unique_ptr<T>>& requireNonEmpty(const std::vector<std::unique_ptr<T>>& items, const char* what) {
    if (items.empty()) throw std::invalid_argument(std::string(what) + " must not be empty");
    return requireNoNulls(items, what);
}

}  // namespace game::core::detail
