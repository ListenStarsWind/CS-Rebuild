#define BOOST_TEST_MODULE BubbleSort
#include <boost/test/unit_test.hpp>

#include <array>
#include <cstddef>
#include <list>
#include <string>

#include "bubble_sort.hpp"
#include "operations.hpp"

BOOST_AUTO_TEST_CASE(default_comparator_sorts_ascending) {
    std::array values{1, 3, 2};
    const std::array expected{1, 2, 3};

    // 第一对无需交换，仍须继续比较后面的元素。
    wind::bubble_sort(values.begin(), values.end());

    BOOST_CHECK_EQUAL_COLLECTIONS(
        values.begin(), values.end(), expected.begin(), expected.end());
}

BOOST_AUTO_TEST_CASE(custom_comparator_sorts_only_the_given_range) {
    std::array values{90, 2, 1, 3, 80};
    const std::array expected{90, 3, 2, 1, 80};

    // 当前实现用 cmp(左, 右) 判断是否交换，因此 less 对应降序。
    wind::bubble_sort(values.begin() + 1, values.end() - 1, wind::less<int>{});

    BOOST_CHECK_EQUAL_COLLECTIONS(
        values.begin(), values.end(), expected.begin(), expected.end());
}

BOOST_AUTO_TEST_CASE(equal_keys_keep_their_original_order_in_a_list) {
    struct Record {
        int key;
        char id;
    };

    std::list<Record> records{{2, 'A'}, {1, 'B'}, {2, 'C'}, {1, 'D'}};

    wind::bubble_sort(records.begin(), records.end(),
                      [](const Record& left, const Record& right) {
                          return left.key > right.key;
                      });

    std::array<int, 4> expected_keys{1, 1, 2, 2};
    std::string ids;
    BOOST_REQUIRE_EQUAL(records.size(), expected_keys.size());
    auto key = expected_keys.begin();
    for (const auto& record : records) {
        BOOST_TEST(record.key == *key);
        ++key;
        ids.push_back(record.id);
    }
    BOOST_TEST(ids == "BDAC");
}

BOOST_AUTO_TEST_CASE(sorted_input_stops_after_the_first_pass) {
    const std::array expected{1, 2, 3, 4, 5};
    auto values = expected;
    std::size_t comparisons = 0;

    wind::bubble_sort(values.begin(), values.end(),
                      [&comparisons](int left, int right) {
                          ++comparisons;
                          return left > right;
                      });

    BOOST_TEST(comparisons == values.size() - 1);
    BOOST_CHECK_EQUAL_COLLECTIONS(
        values.begin(), values.end(), expected.begin(), expected.end());
}

BOOST_AUTO_TEST_CASE(empty_and_single_element_ranges_need_no_comparisons) {
    std::array values{42};
    std::size_t comparisons = 0;
    const auto compare = [&comparisons](int left, int right) {
        ++comparisons;
        return left > right;
    };

    wind::bubble_sort(values.end(), values.end(), compare);
    wind::bubble_sort(values.begin(), values.end(), compare);

    BOOST_TEST(comparisons == 0u);
    BOOST_TEST(values.front() == 42);
}
