#include <functional>
#include <iterator>

template <std::random_access_iterator Iterator, class Compare = std::less<>>
    requires std::sortable<Iterator, Compare>
void heap_sort(Iterator first, Iterator last, Compare cmp = {}) {
    using difference_type = std::iter_difference_t<Iterator>;

    const auto comes_before = [first, &cmp](difference_type a, difference_type b) {
        return std::invoke(cmp, *(first + a), *(first + b));
    };

    const auto adjust_down = [&](difference_type parent, difference_type count) {
        while (parent < count / 2) {
            difference_type child = 2 * parent + 1;
            const difference_type right = child + 1;
            if (right < count && comes_before(child, right)) {
                child = right;
            }
            if (!comes_before(parent, child)) {
                break;
            }

            std::ranges::iter_swap(first + parent, first + child);
            parent = child;
        }
    };

    const difference_type count = last - first;
    for (difference_type parent = count / 2; parent > 0;) {
        adjust_down(--parent, count);
    }

    for (difference_type heap_size = count; heap_size > 1;) {
        --heap_size;
        std::ranges::iter_swap(first, first + heap_size);
        adjust_down(0, heap_size);
    }
}
