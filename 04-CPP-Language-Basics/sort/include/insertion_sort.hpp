#pragma once

#include <iterator>

#include "operations.hpp"

namespace wind {
template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
void insert_sort(It first, It last, Compare cmp = {}) {
    if (first == last) return;

    auto start = first;
    ++start;
    for (; start != last; ++start) {
        auto curr = start;
        while (curr != first) {
            auto prev = curr;
            --prev;

            if (cmp(*prev, *curr)) {
                std::ranges::iter_swap(prev, curr);
                curr = prev;
                continue;
            }
            break;
        }
    }
}

template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
void shell_sort1(It first, It last, Compare cmp = {}) {
    using difference_type = std::iter_difference_t<It>;

    for (difference_type gap = 3; gap > 0; gap /= 2) {
        auto start = first;
        std::ranges::advance(start, gap, last);
        for (; start != last; ++start) {
            auto curr = start;
            auto prev = curr;
            while (!std::ranges::advance(prev, -gap, first)) {
                if (cmp(*prev, *curr)) {
                    std::ranges::iter_swap(prev, curr);
                    curr = prev;
                    continue;
                }
                break;
            }
        }
    }
}

template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
void shell_sort2(It first, It last, Compare cmp = {}) {
    using difference_type = std::iter_difference_t<It>;

    for (difference_type gap = 3; gap > 0; gap /= 2) {
        auto start = first;
        auto finish = start;
        std::ranges::advance(finish, gap, last);
        if (finish == last) continue;
        for (; start != finish; ++start) {
            auto compare_begin = start;
            while (!std::ranges::advance(compare_begin, gap, last) && compare_begin != last) {
                auto curr = compare_begin;
                auto prev = curr;
                while (!std::ranges::advance(prev, -gap, start)) {
                    if (cmp(*prev, *curr)) {
                        std::ranges::iter_swap(prev, curr);
                        curr = prev;
                        continue;
                    }
                    break;
                }
            }
        }
    }
}

template<std::random_access_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
void shell_sort(It first, It last, Compare cmp = {}){
    using difference_type = std::iter_difference_t<It>;

    difference_type size = last - first;
      for (difference_type gap = size / 2; gap > 0; gap /= 2) {
        auto start = first;
        std::ranges::advance(start, gap, last);
        for (; start != last; ++start) {
            auto curr = start;
            auto prev = curr;
            while (!std::ranges::advance(prev, -gap, first)) {
                if (cmp(*prev, *curr)) {
                    std::ranges::iter_swap(prev, curr);
                    curr = prev;
                    continue;
                }
                break;
            }
        }
    }
}

}  // namespace wind
