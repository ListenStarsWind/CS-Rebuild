#pragma once

#include <iterator>
#include <queue>
#include <stack>
#include <utility>

#include "operations.hpp"

namespace wind {
template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
It partition_by_swap(It first, It last, const Compare& cmp) {
    auto key = first;

    while (first != last) {
        while (!std::ranges::advance(last, -1, first) && !cmp(*key, *last));
        while (!cmp(*first, *key) && !std::ranges::advance(first, 1, last));
        if (first != last) std::ranges::iter_swap(first, last);
    }
    if (key != last) std::ranges::iter_swap(key, last);
    return last;
}

template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
It partition_with_hole(It first, It last, const Compare& cmp) {
    using value_type = std::iter_value_t<It>;

    value_type key(std::ranges::iter_move(first));
    auto hole = first;

    while (first != last) {
        do {
            --last;
        } while (first != last && !cmp(key, *last));
        if (first != last) {
            *hole = std::ranges::iter_move(last);
            hole = last;
        }
        while (first != last && !cmp(*first, key)) ++first;
        if (first != last) {
            *hole = std::ranges::iter_move(first);
            hole = first;
        }
    }
    *last = std::move(key);
    return last;
}

template <std::forward_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
It partition_with_forward_scan(It first, It last, const Compare& cmp) {
    auto key = first;
    auto boundary = first;

    for (auto scan = std::next(first); scan != last; ++scan) {
        if (cmp(*key, *scan)) {
            ++boundary;
            if (boundary != scan) {
                std::ranges::iter_swap(boundary, scan);
            }
        }
    }

    if (key != boundary) {
        std::ranges::iter_swap(key, boundary);
    }
    return boundary;
}

template <std::bidirectional_iterator It, class Compare>
    requires std::indirectly_swappable<It, It>
std::pair<It, It> partition_three_way(It first, It last, const Compare& cmp) {
    auto before_end = std::next(first);
    auto scan = before_end;
    auto after_begin = last;

    while (scan != after_begin) {
        if (cmp(*first, *scan)) {
            if (before_end != scan) {
                std::ranges::iter_swap(before_end, scan);
            }
            ++before_end;
            ++scan;
        } else if (cmp(*scan, *first)) {
            --after_begin;
            if (scan != after_begin) {
                std::ranges::iter_swap(scan, after_begin);
            }
        } else {
            ++scan;
        }
    }

    auto equal_first = std::prev(before_end);
    if (equal_first != first) {
        std::ranges::iter_swap(first, equal_first);
    }

    return {equal_first, after_begin};
}

template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>>
    requires std::indirectly_swappable<It, It>
void quick_sort_three_way(It first, It last, const Compare& cmp = {}) {
    std::stack<std::pair<It, It>> pending;
    pending.emplace(first, last);

    while (!pending.empty()) {
        auto [begin, end] = pending.top();
        pending.pop();

        if (begin == end || std::next(begin) == end) continue;

        auto pivot = choose_pivot(begin, end, cmp);
        if (pivot != begin) {
            std::ranges::iter_swap(begin, pivot);
        }

        auto [equal_first, equal_last] = partition_three_way(begin, end, cmp);

        pending.emplace(equal_last, end);
        pending.emplace(begin, equal_first);
    }
}

template <std::input_iterator It, class Compare>
It median_of_three(It a, It b, It c, const Compare& cmp) {
    if (cmp(*a, *c)) {
        std::swap(a, c);
    }

    if (cmp(*a, *b)) {
        return a;
    }

    if (cmp(*b, *c)) {
        return c;
    }

    return b;
}

template <std::bidirectional_iterator It, class Compare>
It choose_pivot(It first, It last, const Compare& cmp) {
    auto fast = first;
    auto mid = first;
    auto tail = std::prev(last);

    while (!std::ranges::advance(fast, 2, last)) ++mid;

    if (mid == tail) return first;

    return median_of_three(first, mid, tail, cmp);
}

template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>,
          class Partition = It (*)(It, It, const Compare&)>
    requires std::indirectly_swappable<It, It>
void Hoare_sort(It first, It last, const Compare& cmp = {},
                const Partition& partition = partition_by_swap<It, Compare>) {
    if (first == last || std::next(first) == last) return;

    auto pivot = choose_pivot(first, last, cmp);
    if (pivot != first) {
        std::ranges::iter_swap(first, pivot);
    }

    auto key = partition(first, last, cmp);
    Hoare_sort(first, key, cmp, partition);
    Hoare_sort(std::next(key), last, cmp, partition);
}

template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>,
          class Partition = It (*)(It, It, const Compare&)>
    requires std::indirectly_swappable<It, It>
void quick_sort_dfs(It first, It last, const Compare& cmp = {},
                    const Partition& partition = partition_by_swap<It, Compare>) {
    using stack = std::stack<std::pair<It, It>>;
    stack s;
    s.emplace(first, last);

    while (!s.empty()) {
        auto [begin, end] = s.top();
        s.pop();

        if (begin == end || std::next(begin) == end) continue;

        auto pivot = choose_pivot(begin, end, cmp);
        if (pivot != begin) {
            std::ranges::iter_swap(begin, pivot);
        }

        auto key = partition(begin, end, cmp);
        s.emplace(std::next(key), end);
        s.emplace(begin, key);
    }
}

template <std::bidirectional_iterator It, class Compare = greater<std::iter_value_t<It>>,
          class Partition = It (*)(It, It, const Compare&)>
    requires std::indirectly_swappable<It, It>
void quick_sort_bfs(It first, It last, const Compare& cmp = {},
                    const Partition& partition = partition_by_swap<It, Compare>) {
    std::queue<std::pair<It, It>> pending;
    pending.emplace(first, last);

    while (!pending.empty()) {
        auto [begin, end] = pending.front();
        pending.pop();

        if (begin == end || std::next(begin) == end) continue;

        auto pivot = choose_pivot(begin, end, cmp);
        if (pivot != begin) {
            std::ranges::iter_swap(begin, pivot);
        }

        auto key = partition(begin, end, cmp);
        pending.emplace(begin, key);
        pending.emplace(std::next(key), end);
    }
}

}  // namespace wind
