#pragma once

#include <iterator>

#include "operations.hpp"

namespace wind {
template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
void bubble_sort(It first, It last, Compare cmp = {}) {
    for (auto end = last; first != end; --end) {
        bool swapped = false;

        auto left = first;
        auto right = left;
        ++right;

        for (; right != end; ++left, ++right) {
            if (cmp(*left, *right)) {
                std::ranges::iter_swap(left, right);
                swapped = true;
            }
        }

        if (!swapped) {
            break;
        }
    }
}
}  // namespace wind
