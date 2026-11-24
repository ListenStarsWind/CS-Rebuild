#pragma once

#include <iterator>

#include "operations.hpp"

namespace wind {
template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
void selection_sort(It first, It last, Compare cmp = {}) {
    while (first != last) {
        --last;

        if (first == last) break;

        if (cmp(*first, *last)) {
            std::ranges::iter_swap(first, last);
        }

        for (auto scan = std::next(first); scan != last; ++scan) {
            if (cmp(*first, *scan)) {
                std::ranges::iter_swap(first, scan);
            } else if (cmp(*scan, *last)) {
                std::ranges::iter_swap(scan, last);
            }
        }

        ++first;
    }
}
}  // namespace wind
