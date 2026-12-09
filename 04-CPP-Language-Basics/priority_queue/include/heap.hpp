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

   public:
    // TODD: 尚不能认为 ctnr 本身是满足堆序的, 所以该接口现在不能使用
    template <class Predicate>
        requires std::constructible_from<compare_storage_type, Predicate&&>
    explicit priority_queue(Predicate&& cmp, const container_type& ctnr)
        : _cmp(std::forward<Predicate>(cmp)), _con(ctnr) {
        throw std::logic_error("TODD");
    }

    template <class Predicate = compare_type>
        requires std::constructible_from<compare_storage_type, Predicate&&>
    priority_queue(Predicate&& cmp = compare_type{}, container_type&& con = container_type{})
        : _cmp(std::forward<Predicate>(cmp)), _con(std::move(con)) {}

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    explicit priority_queue(const Alloc& alloc) : _cmp(compare_type{}), _con(alloc) {}

    template <class Predicate, class Alloc>
        requires std::constructible_from<compare_storage_type, Predicate&&> &&
                     std::uses_allocator_v<container_type, Alloc>
    priority_queue(Predicate&& cmp, const Alloc& alloc)
        : _cmp(std::forward<Predicate>(cmp)), _con(alloc) {}

    // TODD: 尚不能认为 ctnr 本身是满足堆序的, 所以该接口现在不能使用
    template <class Predicate, class Alloc>
        requires std::constructible_from<compare_storage_type, Predicate&&> &&
                     std::uses_allocator_v<container_type, Alloc>
    priority_queue(Predicate&& cmp, const container_type& ctnr, const Alloc& alloc)
        : _cmp(std::forward<Predicate>(cmp)), _con(ctnr, alloc) {
        throw std::logic_error("TODD");
    }

    // TODD: 尚不能认为 ctnr 本身是满足堆序的, 所以该接口现在不能使用
    template <class Predicate, class Alloc>
        requires std::constructible_from<compare_storage_type, Predicate&&> &&
                     std::uses_allocator_v<container_type, Alloc>
    priority_queue(Predicate&& cmp, container_type&& ctnr, const Alloc& alloc)
        : _cmp(std::forward<Predicate>(cmp)), _con(std::move(ctnr), alloc) {
        throw std::logic_error("TODD");
    }

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    priority_queue(const self_type& x, const Alloc& alloc) : _cmp(x._cmp), _con(x._con, alloc) {}

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    priority_queue(self_type&& x, const Alloc& alloc)
        : _cmp(std::move(x._cmp)), _con(std::move(x._con), alloc) {}

    // TODD: 等待后续区间插入完善
    template <std::input_iterator InputIterator, class Predicate>
        requires std::sentinel_for<InputIterator, InputIterator> &&
                     std::is_constructible_v<value_type, std::iter_reference_t<InputIterator>> &&
                     std::constructible_from<compare_storage_type, Predicate&&>
    priority_queue(InputIterator first, InputIterator last, Predicate&& cmp,
                   container_type&& ctnr = container_type{})
        : _cmp(std::forward<Predicate>(cmp)), _con(std::move(ctnr)) {
        throw std::logic_error("TODD");
    }

    size_type size() const {
        return _con.size();
    }

    template <class... Args>
    void emplace(Args&&... args) {
        auto oldSize = size();
        ensure_capacity(oldSize + 1);
        _con.emplace_back(std::forward<Args>(args)...);
        adjust_up(oldSize);
    }

    void push(const_reference val) {
        emplace(val);
    }

    void push(value_type&& val) {
        emplace(std::move(val));
    }

   private:
    compare_storage_type _cmp;
    container_type _con;
};

}  // namespace wind
