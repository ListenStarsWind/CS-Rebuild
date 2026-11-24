#define BOOST_TEST_MODULE InsertionAndShellSort
#include <boost/test/unit_test.hpp>

#include <array>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <list>
#include <numeric>
#include <utility>
#include <vector>

#include "insertion_sort.hpp"
#include "operations.hpp"
#include "shell_sort.hpp"

namespace {

template <class Container, class Sort>
void check_sort(Sort sort) {
    const std::array expected{-3, -1, 0, 2, 2, 4, 5, 7, 8};
    for (auto values : {Container{7, -1, 8, 2, 0, 5, -3, 4, 2},
                        Container(expected.begin(), expected.end()),
                        Container(expected.rbegin(), expected.rend())}) {
        sort(values.begin(), values.end());
        BOOST_CHECK_EQUAL_COLLECTIONS(
            values.begin(), values.end(), expected.begin(), expected.end());
    }

    Container values{90, 2, -1, 2, 4, 0, 80};
    const std::array descending{90, 4, 2, 2, 0, -1, 80};
    sort(std::next(values.begin()), std::prev(values.end()), wind::less<int>{});
    BOOST_CHECK_EQUAL_COLLECTIONS(
        values.begin(), values.end(), descending.begin(), descending.end());

    std::size_t comparisons = 0;
    const auto cmp = [&comparisons](int left, int right) {
        ++comparisons;
        return left > right;
    };

    Container empty;
    sort(empty.begin(), empty.end(), cmp);
    Container single{42};
    sort(single.begin(), single.end(), cmp);
    BOOST_TEST(empty.empty());
    BOOST_TEST(single.front() == 42);
    BOOST_TEST(comparisons == 0u);

    // 长度为 3 时，固定间隔版的首轮恰好跨到 last。
    Container short_range{3, 1, 2};
    const std::array short_expected{1, 2, 3};
    sort(short_range.begin(), short_range.end());
    BOOST_CHECK_EQUAL_COLLECTIONS(short_range.begin(), short_range.end(),
                                  short_expected.begin(), short_expected.end());
}

} // namespace

BOOST_AUTO_TEST_CASE(insertion_sort_on_bidirectional_iterators) {
    check_sort<std::list<int>>([](auto first, auto last, auto... compare) {
        wind::insert_sort(first, last, compare...);
    });

    // 相同键的记录应保留原来的相对顺序。
    using Record = std::pair<int, char>;
    std::list<Record> records{{2, 'A'}, {1, 'B'}, {2, 'C'}, {1, 'D'}};
    wind::insert_sort(records.begin(), records.end(),
                      [](const Record& left, const Record& right) {
                          return left.first > right.first;
                      });
    const std::array expected{Record{1, 'B'}, Record{1, 'D'},
                              Record{2, 'A'}, Record{2, 'C'}};
    BOOST_REQUIRE_EQUAL(records.size(), expected.size());
    auto record = records.begin();
    for (const auto& [key, id] : expected) {
        BOOST_TEST(record->first == key);
        BOOST_TEST(record->second == id);
        ++record;
    }
}

BOOST_AUTO_TEST_CASE(staircase_shell_sort_on_bidirectional_iterators) {
    check_sort<std::list<int>>([](auto first, auto last, auto... compare) {
        wind::shell_sort1(first, last, compare...);
    });
}

BOOST_AUTO_TEST_CASE(columnwise_shell_sort_on_bidirectional_iterators) {
    check_sort<std::list<int>>([](auto first, auto last, auto... compare) {
        wind::shell_sort2(first, last, compare...);
    });
}

BOOST_AUTO_TEST_CASE(dynamic_shell_sort_on_random_access_iterators) {
    check_sort<std::vector<int>>([](auto first, auto last, auto... compare) {
        wind::shell_sort(first, last, compare...);
    });
}

BOOST_AUTO_TEST_CASE(dynamic_shell_sort_halves_the_gap_until_one) {
    std::array<int, 18> values{};
    std::iota(values.begin(), values.end(), 0);
    std::vector<int> compared_gaps;

    // 输入已升序，每次比较都停止本次插入，数值之差就是位置间隔。
    wind::shell_sort(values.begin(), values.end(), [&](int left, int right) {
        compared_gaps.push_back(right - left);
        return left > right;
    });

    std::vector<int> expected;
    expected.insert(expected.end(), 9, 9);
    expected.insert(expected.end(), 14, 4);
    expected.insert(expected.end(), 16, 2);
    expected.insert(expected.end(), 17, 1);
    BOOST_CHECK_EQUAL_COLLECTIONS(compared_gaps.begin(), compared_gaps.end(),
                                  expected.begin(), expected.end());
}

BOOST_AUTO_TEST_CASE(fixed_gap_versions_visit_the_groups_in_different_orders) {
    const std::array values{0, 1, 2, 3, 4, 5, 6, 7, 8};

    auto staircase = values;
    std::vector<int> staircase_order;
    wind::shell_sort1(staircase.begin(), staircase.end(), [&](int left, int right) {
        if (right - left == 3) staircase_order.push_back(right);
        return left > right;
    });

    auto columns = values;
    std::vector<int> column_order;
    wind::shell_sort2(columns.begin(), columns.end(), [&](int left, int right) {
        if (right - left == 3) column_order.push_back(right);
        return left > right;
    });

    const std::array expected_staircase{3, 4, 5, 6, 7, 8};
    const std::array expected_columns{3, 6, 4, 7, 5, 8};
    BOOST_CHECK_EQUAL_COLLECTIONS(staircase_order.begin(), staircase_order.end(),
                                  expected_staircase.begin(), expected_staircase.end());
    BOOST_CHECK_EQUAL_COLLECTIONS(column_order.begin(), column_order.end(),
                                  expected_columns.begin(), expected_columns.end());
}
