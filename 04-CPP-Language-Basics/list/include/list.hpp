#pragma once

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
    using pointer = typename allocator_traits_type::pointer;
    using const_pointer = typename allocator_traits_type::const_pointer;
    using difference_type = typename allocator_traits_type::difference_type;
    using size_type = typename allocator_traits_type::size_type;

   private:
    link_type _head;
    size_type _size = 0;
    node_allocator_type _alloc;

   private:
   public:
};

}  // namespace wind
