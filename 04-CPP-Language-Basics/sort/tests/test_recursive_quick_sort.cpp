#define BOOST_TEST_MODULE RecursiveQuickSort
#include <boost/test/unit_test.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <list>
#include <numeric>
#include <random>
#include <string_view>
#include <utility>
#include <vector>

#include "quick_sort.hpp"

namespace {

struct CountingCompare {
    std::uint64_t& calls;
    bool descending = false;

    bool operator()(int left, int right) const {
        ++calls;
        return descending ? left < right : left > right;
    }
};

template <class It>
using Partition = It (*)(It, It, const CountingCompare&);

template <class It>
auto partition_methods() {
    using Method = std::pair<std::string_view, Partition<It>>;
    return std::array{
        Method{"swap", wind::partition_by_swap<It, CountingCompare>},
        Method{"hole", wind::partition_with_hole<It, CountingCompare>},
        Method{"forward", wind::partition_with_forward_scan<It, CountingCompare>},
    };
}

template <class Container>
void check_short_inputs() {
    using It = typename Container::iterator;

    for (const Container& input : {Container{}, Container{42}, Container{2, 1},
                                   Container{1, 2}, Container{2, 2},
                                   Container{5, 1, 4, 1, 3, 2, 5}}) {
        std::vector<int> expected(input.begin(), input.end());
        std::ranges::sort(expected);

        auto data = input;
        wind::Hoare_sort(data.begin(), data.end());
        BOOST_CHECK_EQUAL_COLLECTIONS(data.begin(), data.end(),
                                      expected.begin(), expected.end());

        std::ranges::reverse(expected);
        for (const auto& [name, method] : partition_methods<It>()) {
            BOOST_TEST_CONTEXT("partition=" << name << ", size=" << input.size()) {
                data = input;
                std::uint64_t calls = 0;
                wind::Hoare_sort(data.begin(), data.end(), CountingCompare{calls, true}, method);
                BOOST_CHECK_EQUAL_COLLECTIONS(data.begin(), data.end(),
                                              expected.begin(), expected.end());
            }
        }
    }
}

template <class It>
struct PendingRange {
    It first;
    It last;
    std::size_t depth;
};

struct Profile {
    std::uint64_t comparisons = 0;
    std::size_t partitions = 0;
    std::size_t max_depth = 0;
    std::chrono::microseconds elapsed{};
};

template <class It>
Profile measure(It first, It last, Partition<It> method) {
    Profile result;
    std::vector<PendingRange<It>> pending;

    const auto remember = [&pending](It begin, It end, std::size_t depth) {
        if (begin != end && std::next(begin) != end) {
            pending.push_back({begin, end, depth});
        }
    };

    remember(first, last, 1);

    const auto observe = [&](It begin, It end, const CountingCompare& cmp) {
        BOOST_REQUIRE(!pending.empty());
        const auto range = pending.back();
        pending.pop_back();
        BOOST_REQUIRE(begin == range.first && end == range.last);

        ++result.partitions;
        result.max_depth = std::max(result.max_depth, range.depth);
        auto pivot = method(begin, end, cmp);

        // 排序先递归左区间，再递归右区间，因此测试按相反顺序登记。
        remember(std::next(pivot), end, range.depth + 1);
        remember(begin, pivot, range.depth + 1);
        return pivot;
    };

    const auto start = std::chrono::steady_clock::now();
    wind::Hoare_sort(first, last, CountingCompare{result.comparisons}, observe);
    result.elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - start);
    BOOST_REQUIRE(pending.empty());
    return result;
}

} // namespace

BOOST_AUTO_TEST_CASE(recursive_quicksort_correctness) {
    check_short_inputs<std::vector<int>>();
    check_short_inputs<std::list<int>>();
}

BOOST_AUTO_TEST_CASE(recursive_quicksort_profile) {
    std::cout << "size,input,partition,comparisons,partitions,max_partition_depth,"
                 "instrumented_us\n";

    for (const int size : {1024, 2048, 4096}) {
        std::vector<int> ascending(size);
        std::iota(ascending.begin(), ascending.end(), 0);
        auto descending = ascending;
        std::ranges::reverse(descending);
        auto shuffled = ascending;
        std::mt19937 random{42};
        std::shuffle(shuffled.begin(), shuffled.end(), random);
        const std::vector<int> equal(size, 1);

        const std::pair<std::string_view, const std::vector<int>*> cases[] = {
            {"ascending", &ascending}, {"descending", &descending},
            {"shuffled", &shuffled}, {"equal", &equal},
        };

        for (const auto& [input_name, input] : cases) {
            const auto& expected = input_name == "equal" ? equal : ascending;

            using It = std::list<int>::iterator;
            for (const auto& [method_name, method] : partition_methods<It>()) {
                BOOST_TEST_CONTEXT("size=" << size << ", input=" << input_name
                                   << ", partition=" << method_name) {
                    std::list<int> data(input->begin(), input->end());
                    const auto stats = measure(data.begin(), data.end(), method);
                    BOOST_REQUIRE(std::ranges::equal(data, expected));

                    std::cout << size << ',' << input_name << ',' << method_name << ','
                              << stats.comparisons << ',' << stats.partitions << ','
                              << stats.max_depth << ',' << stats.elapsed.count() << '\n';
                }
            }
        }
    }
}
