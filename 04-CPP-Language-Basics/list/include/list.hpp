#pragma once

#include <concepts>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

#include "allocator.hpp"
#include "allocator_traits.hpp"

namespace wind {
class link {
   public:
    link*& prev() noexcept {
        return _prev;
    }
    link*& next() noexcept {
        return _next;
    }

    const link* prev() const noexcept {
        return _prev;
    }
    const link* next() const noexcept {
        return _next;
    }

   private:
    link* _prev = nullptr;
    link* _next = nullptr;
};

template <class T>
struct node : public link {
    T _value;

    // explicit node(const T& value) : _value(value) {}
    // explicit node(T&& value) : _value(value) {}

    template <class... Args>
        requires std::is_constructible_v<T, Args&&...>  // 约束: 要求 Args 们 可以构造出 T
    explicit node(Args&&... args) : _value(std::forward<Args>(args)...){};
};

namespace detail {
template <bool IsConst, class T, class VoidPtr>
class list_iterator {
   private:
    using access_type = std::conditional_t<IsConst, const T, T>;
    using node_type = wind::node<T>;
    using link_pointer = std::conditional_t<IsConst, const wind::link*, wind::link*>;
    using node_pointer = std::conditional_t<IsConst, const node_type*, node_type*>;

   public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = T;
    using difference_type = typename std::pointer_traits<VoidPtr>::difference_type;
    using reference = access_type&;
    using pointer = typename std::pointer_traits<VoidPtr>::template rebind<access_type>;

    list_iterator() noexcept = default;

    explicit list_iterator(link_pointer current) noexcept : _current(current) {}

    // 允许 iterator 隐式转换为 const_iterator。
    template <bool OtherIsConst>
        requires(IsConst && !OtherIsConst)
    list_iterator(const list_iterator<OtherIsConst, T, VoidPtr>& other) noexcept
        : _current(other.base()) {}

    link_pointer base() const noexcept {
        return _current;
    }

    reference operator*() const noexcept {
        // 解引用的前提是当前位置指向有效数据节点。
        return static_cast<node_pointer>(_current)->_value;
    }

    pointer operator->() const {
        return std::pointer_traits<pointer>::pointer_to(operator*());
    }

    list_iterator& operator++() noexcept {
        _current = _current->next();
        return *this;
    }

    list_iterator operator++(int) noexcept {
        auto previous = *this;
        ++*this;
        return previous;
    }

    list_iterator& operator--() noexcept {
        _current = _current->prev();
        return *this;
    }

    list_iterator operator--(int) noexcept {
        auto previous = *this;
        --*this;
        return previous;
    }

    // 普通迭代器和常量迭代器可以直接比较位置。
    template <bool OtherIsConst>
    bool operator==(const list_iterator<OtherIsConst, T, VoidPtr>& other) const noexcept {
        return _current == other.base();
    }

   private:
    link_pointer _current = nullptr;
};
}  // namespace detail

template <class T, class Alloc = wind::allocator<T>>
    requires(std::is_object_v<T> && !std::is_array_v<T>)
class list {
   public:
    using value_type = T;
    using allocator_type = Alloc;

   private:
    using allocator_traits_type = wind::allocator_traits<allocator_type>;
    using node_type = wind::node<value_type>;
    using link_type = wind::link;
    using node_allocator_type = typename allocator_traits_type::template rebind_alloc<node_type>;
    using node_allocator_traits_type =
        typename allocator_traits_type::template rebind_traits<node_type>;
    using self_type = list<value_type, allocator_type>;

    static_assert(std::is_same_v<value_type, typename allocator_traits_type::value_type>,
                  "wind::list: allocator_traits value_type must match T");

   public:
    using reference = value_type&;
    using const_reference = const value_type&;
    using rvalue_reference = value_type&&;
    using pointer = typename allocator_traits_type::pointer;
    using void_pointer = typename allocator_traits_type::void_pointer;
    using const_pointer = typename allocator_traits_type::const_pointer;
    using difference_type = typename allocator_traits_type::difference_type;
    using size_type = typename allocator_traits_type::size_type;
    using iterator = detail::list_iterator<false, value_type, void_pointer>;
    using const_iterator = detail::list_iterator<true, value_type, void_pointer>;

   private:
    link_type _head;
    size_type _size = 0;
    node_allocator_type _alloc;

   private:
    template <class... Args>
    node_type* create_node(Args&&... args) {
        auto* p = node_allocator_traits_type::allocate(_alloc, 1);

        try {
            node_allocator_traits_type::construct(_alloc, p, std::forward<Args>(args)...);
        } catch (...) {
            // 节点构造失败，只需归还刚申请的存储。
            node_allocator_traits_type::deallocate(_alloc, p, 1);
            throw;
        }

        return p;
    }

    void destroy_node(node_type* p) noexcept {
        // 调用方已经摘链。这里先销毁节点，再归还存储。
        node_allocator_traits_type::destroy(_alloc, p);
        node_allocator_traits_type::deallocate(_alloc, p, 1);
    }

    template <class Compare>
        requires std::strict_weak_order<Compare&, const_reference, const_reference>
    void merge(self_type& other, Compare comp) {
        if (this == &other) {
            return;
        }

        if (get_allocator() != other.get_allocator()) {
            throw std::logic_error("list::merge requires equal allocators");
        }

        auto left = cbegin();
        auto right = other.cbegin();

        while (left != cend() && right != other.cend()) {
            if (std::invoke(comp, *right, *left)) {
                auto node = right++;
                splice(left, other, node);
            } else {
                ++left;
            }
        }

        if (!other.empty()) {
            splice(cend(), other);
        }
    }

    template <class Compare>
        requires std::strict_weak_order<Compare&, const_reference, const_reference>
    void sort(Compare comp) {
        for (size_type width = 1; width < _size;) {
            auto run_begin = cbegin();
            size_type remaining = _size;

            // 剩余节点超过一段的长度，才有右段可归并。
            while (remaining > width) {
                auto left = run_begin;
                auto right = run_begin;

                for (size_type i = 0; i < width; ++i) {
                    ++right;
                }

                size_type left_remaining = width;
                size_type right_remaining = std::min(width, remaining - width);
                remaining -= width + right_remaining;

                // 在改链之前，记住下一对有序段的起点。
                auto next_run = right;
                for (size_type i = 0; i < right_remaining; ++i) {
                    ++next_run;
                }

                while (left_remaining != 0 && right_remaining != 0) {
                    if (std::invoke(comp, *right, *left)) {
                        // 先让 right 前进，再把原节点接到 left 前面。
                        auto node = right++;
                        splice(left, *this, node);
                        --right_remaining;
                    } else {
                        // 两边等价时先走左段，保持稳定性。
                        ++left;
                        --left_remaining;
                    }
                }

                run_begin = next_run;
            }

            // 本轮已覆盖整条链表，也避免 width 翻倍溢出。
            if (width >= _size - width) {
                break;
            }
            width *= 2;
        }
    }

   public:
    explicit list(const allocator_type& alloc) : _alloc(alloc) {
        _head.prev() = &_head;
        _head.next() = &_head;
    }

    list() : list(allocator_type{}) {}

    explicit list(size_type n, const allocator_type& alloc = allocator_type{}) : list(alloc) {
        for (size_type i = 0; i < n; ++i) {
            emplace_back();
        }
    }

    list(size_type n, const_reference val, const allocator_type& alloc = allocator_type{})
        : list(alloc) {
        insert(cbegin(), n, val);
    }

    template <std::input_iterator InputIterator>
        requires std::sentinel_for<InputIterator, InputIterator> &&
                 std::is_constructible_v<value_type, std::iter_reference_t<InputIterator>>
    list(InputIterator first, InputIterator last, const allocator_type& alloc = allocator_type{})
        : list(alloc) {
        insert(cbegin(), first, last);
    }

    list(std::initializer_list<value_type> il, const allocator_type& alloc = allocator_type{})
        : list(alloc) {
        insert(cbegin(), il);
    }

    list(const self_type& other)
        : list(
              allocator_traits_type::select_on_container_copy_construction(other.get_allocator())) {
        insert(cbegin(), other.cbegin(), other.cend());
    }

    list(const self_type& l, const allocator_type& alloc) : list(alloc) {
        insert(cbegin(), l.cbegin(), l.cend());
    }

    list(self_type&& l) noexcept(std::is_nothrow_move_constructible_v<node_allocator_type>)
        : _alloc(std::move(l._alloc)) {
        if (l.empty()) {
            _head.next() = &_head;
            _head.prev() = &_head;
        } else {
            _head.next() = l._head.next();
            _head.prev() = l._head.prev();

            _head.next()->prev() = &_head;
            _head.prev()->next() = &_head;
        }

        _size = std::exchange(l._size, 0);
        l._head.next() = &l._head;
        l._head.prev() = &l._head;
    }

    list(self_type&& l, const allocator_type& alloc) : list(alloc) {
        if (l.empty()) {
            return;
        }

        if (!(_alloc == l._alloc)) {
            insert(cbegin(), std::make_move_iterator(l.begin()), std::make_move_iterator(l.end()));
            return;
        }

        _head.next() = l._head.next();
        _head.prev() = l._head.prev();

        _head.next()->prev() = &_head;
        _head.prev()->next() = &_head;
        _size = std::exchange(l._size, 0);

        l._head.next() = &l._head;
        l._head.prev() = &l._head;
    }

    self_type& operator=(const self_type& other) {
        if (this == &other) {
            return *this;
        }

        clear();

        if constexpr (allocator_traits_type::propagate_on_container_copy_assignment::value) {
            _alloc = other._alloc;
        }

        insert(cbegin(), other.cbegin(), other.cend());
        return *this;
    }

    self_type& operator=(std::initializer_list<value_type> il) {
        clear();

        insert(cbegin(), il);
        return *this;
    }

    self_type& operator=(self_type&& other) {
        if (this == &other) {
            return *this;
        }

        clear();

        if constexpr (allocator_traits_type::propagate_on_container_move_assignment::value) {
            _alloc = std::move(other._alloc);
        } else if (!(_alloc == other._alloc)) {
            insert(cend(), std::make_move_iterator(other.begin()),
                   std::make_move_iterator(other.end()));
            return *this;
        }

        if (other.empty()) {
            return *this;
        }

        _head.next() = other._head.next();
        _head.prev() = other._head.prev();
        _head.next()->prev() = &_head;
        _head.prev()->next() = &_head;
        _size = std::exchange(other._size, 0);

        other._head.next() = &other._head;
        other._head.prev() = &other._head;
        return *this;
    }

    void merge(self_type& other) {
        merge(other, std::less<value_type>{});
    }

    void sort() {
        sort(std::less<value_type>{});
    }

    void splice(const_iterator position, self_type& other) {
        if (this == &other) {
            throw std::logic_error("list::splice cannot transfer a list into itself");
        }

        if (get_allocator() != other.get_allocator()) {
            throw std::logic_error("list::splice requires equal allocators");
        }

        if (other.empty()) {
            return;
        }

        auto* pos = const_cast<link_type*>(position.base());
        link_type* prev = pos->prev();
        link_type* first = other._head.next();
        link_type* last = other._head.prev();

        prev->next() = first;
        first->prev() = prev;
        last->next() = pos;
        pos->prev() = last;

        other._head.next() = &other._head;
        other._head.prev() = &other._head;
        _size += std::exchange(other._size, 0);
    }

    void splice(const_iterator position, self_type&& other) {
        splice(position, other);
    }

    void splice(const_iterator position, self_type& other, const_iterator i) {
        if (this != &other && get_allocator() != other.get_allocator()) {
            throw std::logic_error("list::splice requires equal allocators");
        }

        auto* pos = const_cast<link_type*>(position.base());
        auto* x = const_cast<link_type*>(i.base());
        link_type* next_x = x->next();

        if (pos == x || pos == next_x) {
            return;
        }

        // 从来源链表摘下 x。
        link_type* prev_x = x->prev();
        prev_x->next() = next_x;
        next_x->prev() = prev_x;

        // 把 x 接到 position 前面。
        link_type* prev = pos->prev();
        prev->next() = x;
        x->prev() = prev;
        x->next() = pos;
        pos->prev() = x;

        if (this != &other) {
            ++_size;
            --other._size;
        }
    }

    void splice(const_iterator position, self_type& other, const_iterator first,
                const_iterator last) {
        const bool same_list = this == &other;
        if (!same_list && get_allocator() != other.get_allocator()) {
            throw std::logic_error("list::splice requires equal allocators");
        }

        if (first == last || (same_list && position == last)) {
            return;
        }

        size_type moved = 0;
        if (!same_list) {
            for (auto it = first; it != last; ++it) {
                ++moved;
            }
        }

        auto* pos = const_cast<link_type*>(position.base());
        auto* first_node = const_cast<link_type*>(first.base());
        auto* after_range = const_cast<link_type*>(last.base());

        link_type* before_range = first_node->prev();
        link_type* last_node = after_range->prev();

        // 摘下 [first, last)，让来源链表的两侧重新相连。
        before_range->next() = after_range;
        after_range->prev() = before_range;

        // 把整段接到 position 前面。
        link_type* before_pos = pos->prev();
        before_pos->next() = first_node;
        first_node->prev() = before_pos;
        last_node->next() = pos;
        pos->prev() = last_node;

        if (!same_list) {
            _size += moved;
            other._size -= moved;
        }
    }

    void splice(const_iterator position, self_type&& other, const_iterator first,
                const_iterator last) {
        splice(position, other, first, last);
    }

    void splice(const_iterator position, self_type&& other, const_iterator i) {
        splice(position, other, i);
    }

    void swap(self_type& other) noexcept(
        allocator_traits_type::propagate_on_container_swap::value ||
        allocator_traits_type::is_always_equal::value) {
        if (this == &other) {
            return;
        }

        if constexpr (allocator_traits_type::propagate_on_container_swap::value) {
            swap(_alloc, other._alloc);
        } else if constexpr (!allocator_traits_type::is_always_equal::value) {
            if (_alloc != other._alloc) {
                throw std::logic_error("Cannot swap lists with unequal allocators");
            }
        }

        std::swap(_head.next(), other._head.next());
        std::swap(_head.prev(), other._head.prev());
        std::swap(_size, other._size);

        auto repair_head = [](self_type& l) {
            if (l.empty()) {
                l._head.next() = &l._head;
                l._head.prev() = &l._head;
            } else {
                l._head.next()->prev() = &l._head;
                l._head.prev()->next() = &l._head;
            }
        };

        repair_head(*this);
        repair_head(other);
    }

    size_type size() const noexcept {
        return _size;
    }

    [[nodiscard]] bool empty() const noexcept {
        return size() == 0;
    }

    size_type max_size() const noexcept {
        return node_allocator_traits_type::max_size(_alloc);
    }

    allocator_type get_allocator() const noexcept {
        return allocator_type(_alloc);
    }

    reference front() {
        if (empty()) {
            throw std::out_of_range("wind::list::front: empty list");
        }
        return static_cast<node_type*>(_head.next())->_value;
    }

    const_reference front() const {
        if (empty()) {
            throw std::out_of_range("wind::list::front: empty list");
        }
        return static_cast<const node_type*>(_head.next())->_value;
    }

    reference back() {
        if (empty()) {
            throw std::out_of_range("wind::list::back: empty list");
        }
        return static_cast<node_type*>(_head.prev())->_value;
    }

    const_reference back() const {
        if (empty()) {
            throw std::out_of_range("wind::list::back: empty list");
        }
        return static_cast<const node_type*>(_head.prev())->_value;
    }

    template <class... Args>
    reference emplace_back(Args&&... args) {
        auto* new_tail = create_node(std::forward<Args>(args)...);
        link_type* old_tail = _head.prev();

        new_tail->prev() = old_tail;
        new_tail->next() = &_head;
        old_tail->next() = new_tail;
        _head.prev() = new_tail;
        ++_size;

        return new_tail->_value;
    }

    template <class... Args>
    reference emplace_front(Args&&... args) {
        auto* new_front = create_node(std::forward<Args>(args)...);
        link_type* old_front = _head.next();

        new_front->prev() = &_head;
        new_front->next() = old_front;
        old_front->prev() = new_front;
        _head.next() = new_front;
        ++_size;

        return new_front->_value;
    }

    template <class... Args>
    iterator emplace(const_iterator position, Args&&... args) {
        auto new_node = create_node(std::forward<Args>(args)...);

        auto pos = const_cast<link_type*>(position.base());
        link_type* prev = pos->prev();

        new_node->prev() = prev;
        new_node->next() = pos;

        prev->next() = new_node;
        pos->prev() = new_node;
        ++_size;

        return iterator(new_node);
    }

    iterator insert(const_iterator position, const_reference val) {
        return emplace(position, val);
    }

    iterator insert(const_iterator position, rvalue_reference val) {
        return emplace(position, std::forward<rvalue_reference>(val));
    }

    iterator insert(const_iterator position, size_type n, const_reference val) {
        if (n == 0) {
            return iterator(const_cast<link_type*>(position.base()));
        }

        auto first_inserted = emplace(position, val);
        for (size_type i = 1; i < n; ++i) {
            emplace(position, val);
        }
        return first_inserted;
    }

    // 自引用属于 UB
    template <std::input_iterator InputIterator>
        requires std::sentinel_for<InputIterator, InputIterator> &&
                 std::is_constructible_v<value_type, std::iter_reference_t<InputIterator>>
    iterator insert(const_iterator position, InputIterator first, InputIterator last) {
        if (first == last) {
            return iterator(const_cast<link_type*>(position.base()));
        }

        auto first_inserted = emplace(position, *first);
        for (++first; first != last; ++first) {
            emplace(position, *first);
        }
        return first_inserted;
    }

    iterator insert(const_iterator position, std::initializer_list<value_type> il) {
        return insert(position, il.begin(), il.end());
    }

    iterator erase(const_iterator position) {
        auto* pos = const_cast<link_type*>(position.base());
        link_type* prev = pos->prev();
        link_type* next = pos->next();

        prev->next() = next;
        next->prev() = prev;
        --_size;

        destroy_node(static_cast<node_type*>(pos));
        return iterator(next);
    }

    iterator erase(const_iterator first, const_iterator last) {
        while (first != last) {
            first = erase(first);
        }
        return iterator(const_cast<link_type*>(last.base()));
    }

    void pop_back() noexcept {
        if (empty()) {
            return;
        }

        auto* old_tail = static_cast<node_type*>(_head.prev());
        link_type* new_tail = old_tail->prev();

        new_tail->next() = &_head;
        _head.prev() = new_tail;
        --_size;

        destroy_node(old_tail);
    }

    void pop_front() noexcept {
        if (empty()) {
            return;
        }

        auto* old_front = static_cast<node_type*>(_head.next());
        link_type* new_front = old_front->next();

        new_front->prev() = &_head;
        _head.next() = new_front;
        --_size;

        destroy_node(old_front);
    }

    void clear() noexcept {
        while (!empty()) {
            pop_back();
        }
    }

    ~list() {
        clear();
    }

    template <class Predicate>
        requires std::predicate<Predicate&, const_reference>
    size_type remove_if(Predicate pred) {
        size_type removed = 0;
        auto curr = cbegin();

        while (curr != cend()) {
            auto it = curr++;
            if (std::invoke(pred, *it)) {
                erase(it);
                ++removed;
            }
        }

        return removed;
    }

    template <class BinaryPredicate>
        requires std::predicate<BinaryPredicate&, const_reference, const_reference>
    size_type unique(BinaryPredicate binary_pred) {
        if (empty()) {
            return 0;
        }

        size_type removed = 0;
        auto kept = cbegin();
        auto curr = kept;
        ++curr;

        while (curr != cend()) {
            if (std::invoke(binary_pred, *kept, *curr)) {
                curr = erase(curr);
                ++removed;
            } else {
                kept = curr;
                ++curr;
            }
        }

        return removed;
    }

    void reverse() noexcept {
        link_type* curr = &_head;

        do {
            link_type* next = curr->next();
            std::swap(curr->prev(), curr->next());
            curr = next;
        } while (curr != &_head);
    }

    size_type remove(const_reference value) {
        return remove_if([value](const_reference current) { return current == value; });
    }

    iterator begin() noexcept {
        return iterator(_head.next());
    }

    const_iterator begin() const noexcept {
        return const_iterator(_head.next());
    }

    const_iterator cbegin() const noexcept {
        return begin();
    }

    iterator end() noexcept {
        return iterator(&_head);
    }

    const_iterator end() const noexcept {
        return const_iterator(&_head);
    }

    const_iterator cend() const noexcept {
        return end();
    }
};

}  // namespace wind
