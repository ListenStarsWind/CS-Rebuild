#pragma once

#include <bit>
#include <functional>
#include <memory>
#include <optional>
#include <type_traits>
#include <vector>

namespace wind {
template <class T, class Container = std::vector<T>,
          class Compare = std::less<typename Container::value_type>>
    requires(std::is_object_v<T> && !std::is_array_v<T> && !std::is_const_v<T> &&
             !std::is_volatile_v<T> &&
             std::strict_weak_order<Compare&, const typename Container::value_type&,
                                    const typename Container::value_type&>)
class priority_queue {
   public:
    using container_type = Container;
    using value_type = typename container_type::value_type;
    using compare_type = Compare;
    using size_type = typename container_type::size_type;
    using reference = typename container_type::reference;
    using const_reference = typename container_type::const_reference;

   private:
    static_assert(std::is_same_v<T, value_type>, "T must match container_type::value_type");
    using compare_storage_type = std::function<bool(const value_type&, const value_type&)>;
    using optional_index_type = std::optional<size_type>;
    using self_type = priority_queue;

   private:
    void ensure_capacity(size_type min_size) {
        const int width = std::bit_width(min_size);
        constexpr int digits = std::numeric_limits<size_type>::digits;

        const size_type target =
            width == 0 ? size_type{0} : std::numeric_limits<size_type>::max() >> (digits - width);
        const size_type limit = _con.max_size();
        _con.reserve(min_size <= limit && target > limit ? limit : target);
    }

    static optional_index_type parent_index(size_type child, size_type count) {
        if (child == 0 || child >= count) return std::nullopt;

        return (child - 1) / 2;
    }

    static optional_index_type left_child_index(size_type parent, size_type count) {
        if (parent >= count / 2) {
            return std::nullopt;
        }
        return 2 * parent + 1;
    }

    static optional_index_type right_child_index(size_type parent, size_type count) {
        if (parent >= count / 2) {
            return std::nullopt;
        }
        const size_type index = 2 * parent + 2;
        if (index >= count) {
            return std::nullopt;
        }
        return index;
    }

    void adjust_up(size_type child) {
        const auto parent_of = [count = _con.size()](size_type index) {
            return parent_index(index, count);
        };

        const auto should_swap = [this](size_type parent, size_type child) {
            return _cmp(_con[parent], _con[child]);
        };

        const auto swap_nodes = [this](size_type parent, size_type child) {
            std::iter_swap(_con.begin() + parent, _con.begin() + child);
        };

        while (auto parent = parent_of(child)) {
            const size_type parent_pos = *parent;
            if (!should_swap(parent_pos, child)) {
                break;
            }
            swap_nodes(parent_pos, child);
            child = parent_pos;
        }
    }

    void build_heap() {
        const size_type count = _con.size();
        for (size_type child = 1; child < count; ++child) {
            adjust_up(child);
        }
    }

    void adjust_down(size_type parent) {
        const auto left_child_of = [count = _con.size()](size_type index) {
            return left_child_index(index, count);
        };

        const auto right_child_of = [count = _con.size()](size_type index) {
            return right_child_index(index, count);
        };

        const auto comes_before = [this](size_type a, size_type b) {
            return _cmp(_con[a], _con[b]);
        };

        const auto swap_nodes = [this](size_type a, size_type b) {
            std::iter_swap(_con.begin() + a, _con.begin() + b);
        };

        while (auto left = left_child_of(parent)) {
            size_type child = *left;
            if (auto right = right_child_of(parent); right && comes_before(child, *right)) {
                child = *right;
            }

            if (!comes_before(parent, child)) {
                break;
            }

            swap_nodes(parent, child);
            parent = child;
        }
    }

   public:
    template <class Predicate>
        requires std::constructible_from<compare_storage_type, Predicate&&>
    explicit priority_queue(Predicate&& cmp, const container_type& ctnr)
        : _con(ctnr), _cmp(std::forward<Predicate>(cmp)) {
        build_heap();
    }

    template <class Predicate = compare_type>
        requires std::constructible_from<compare_storage_type, Predicate&&>
    priority_queue(Predicate&& cmp = compare_type{}, container_type&& con = container_type{})
        : _con(std::move(con)), _cmp(std::forward<Predicate>(cmp)) {
        build_heap();
    }

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    explicit priority_queue(const Alloc& alloc) : _con(alloc), _cmp(compare_type{}) {}

    template <class Predicate, class Alloc>
        requires std::constructible_from<compare_storage_type, Predicate&&> &&
                     std::uses_allocator_v<container_type, Alloc>
    priority_queue(Predicate&& cmp, const Alloc& alloc)
        : _con(alloc), _cmp(std::forward<Predicate>(cmp)) {}

    template <class Predicate, class Alloc>
        requires std::constructible_from<compare_storage_type, Predicate&&> &&
                     std::uses_allocator_v<container_type, Alloc>
    priority_queue(Predicate&& cmp, const container_type& ctnr, const Alloc& alloc)
        : _con(ctnr, alloc), _cmp(std::forward<Predicate>(cmp)) {
        build_heap();
    }

    template <class Predicate, class Alloc>
        requires std::constructible_from<compare_storage_type, Predicate&&> &&
                     std::uses_allocator_v<container_type, Alloc>
    priority_queue(Predicate&& cmp, container_type&& ctnr, const Alloc& alloc)
        : _con(std::move(ctnr), alloc), _cmp(std::forward<Predicate>(cmp)) {
        build_heap();
    }

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    priority_queue(const self_type& x, const Alloc& alloc) : _con(x._con, alloc), _cmp(x._cmp) {}

    // 迭代器区间自引用 ctnr 是未定义行为
    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    priority_queue(self_type&& x, const Alloc& alloc)
        : _con(std::move(x._con), alloc), _cmp(std::move(x._cmp)) {}

    template <std::input_iterator InputIterator, class Predicate>
        requires std::sentinel_for<InputIterator, InputIterator> &&
                     std::is_constructible_v<value_type, std::iter_reference_t<InputIterator>> &&
                     std::constructible_from<compare_storage_type, Predicate&&>
    priority_queue(InputIterator first, InputIterator last, Predicate&& cmp,
                   container_type&& ctnr = container_type{})
        : _con(std::move(ctnr)), _cmp(std::forward<Predicate>(cmp)) {
        while (first != last) {
            _con.emplace_back(*first);
            ++first;
        }
        build_heap();
    }

    size_type size() const {
        return _con.size();
    }

    bool empty() const {
        return size() == 0;
    }

    template <class... Args>
    void emplace(Args&&... args) {
        const size_type old_size = size();
        value_type pending(std::forward<Args>(args)...);

        ensure_capacity(old_size + 1);
        _con.emplace_back(std::move(pending));
        adjust_up(old_size);
    }

    void push(const_reference val) {
        emplace(val);
    }

    void push(value_type&& val) {
        emplace(std::move(val));
    }

    void pop() {
        if (_con.size() > 1) {
            std::iter_swap(_con.begin(), _con.rbegin());
        }

        _con.pop_back();
        adjust_down(0);
    }

    const_reference top() const {
        return _con.front();
    }

   private:
    container_type _con;
    compare_storage_type _cmp;
};

}  // namespace wind
