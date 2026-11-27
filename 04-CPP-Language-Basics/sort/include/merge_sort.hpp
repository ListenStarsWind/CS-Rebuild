#pragma once

#include <iterator>
#include <vector>

#include "insertion_sort.hpp"
#include "operations.hpp"

namespace wind {
template <std::random_access_iterator It, class Compare>
    requires std::indirectly_swappable<It, typename std::vector<std::iter_value_t<It>>::iterator>
void _merge_sort(It first, It last, std::vector<std::iter_value_t<It>>& tmp, const Compare& cmp) {
    if (first == last || std::next(first) == last) return;

    auto ceil_div = [](auto n, auto d) { return n / d + (n % d != 0); };

    size_t size = last - first;
    size_t group_count = ceil_div(size, 10);

    auto begin = first;
    for (size_t i = 0; i < group_count; ++i) {
        auto next_group = begin;
        std::ranges::advance(next_group, 10, last);
        insert_sort(begin, next_group, cmp);
        begin = next_group;
    }

    size_t width_multiplier = 1;
    while (group_count > 1) {
        size_t merge_count = group_count / 2;
        begin = first;
        for (size_t i = 0; i < merge_count; ++i) {
            auto left_curr = begin;
            auto mid = left_curr;
            std::ranges::advance(mid, width_multiplier * 10, last);
            auto right_curr = mid;
            auto end = right_curr;
            std::ranges::advance(end, width_multiplier * 10, last);

            auto buffer_curr = tmp.begin();

            while (left_curr != mid && right_curr != end) {
                if (cmp(*left_curr, *right_curr)) {
                    std::ranges::iter_swap(buffer_curr, right_curr);
                    ++right_curr;
                    ++buffer_curr;
                } else {
                    std::ranges::iter_swap(buffer_curr, left_curr);
                    ++left_curr;
                    ++buffer_curr;
                }
            }

            while (left_curr != mid) {
                std::ranges::iter_swap(buffer_curr, left_curr);
                ++left_curr;
                ++buffer_curr;
            }
            while (right_curr != end) {
                std::ranges::iter_swap(buffer_curr, right_curr);
                ++right_curr;
                ++buffer_curr;
            }

            buffer_curr = tmp.begin();
            while (begin != end) {
                std::ranges::iter_swap(buffer_curr, begin);
                ++buffer_curr;
                ++begin;
            }
        }
        group_count = ceil_div(group_count, 2);
        width_multiplier *= 2;
    }
}

template <std::random_access_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::default_initializable<std::iter_value_t<It>> &&
             std::indirectly_swappable<It, typename std::vector<std::iter_value_t<It>>::iterator>
void merge_sort(It first, It last, const Compare& cmp = {}) {
    if (first == last || std::next(first) == last) return;

    std::vector<std::iter_value_t<It>> tmp(last - first);
    _merge_sort(first, last, tmp, cmp);
}
}  // namespace wind
