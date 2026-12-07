#pragma once

#include <list>
#include <memory>
#include <type_traits>
#include <utility>

namespace wind {
template <class T, class Container = std::list<T>>
    requires(std::is_object_v<T> && !std::is_array_v<T> && !std::is_const_v<T> &&
             !std::is_volatile_v<T>)
class queue {
   public:
    using container_type = Container;
    using value_type = typename container_type::value_type;
    using size_type = typename container_type::size_type;
    using reference = typename container_type::reference;
    using const_reference = typename container_type::const_reference;

   public:
    explicit queue(container_type&& ctnr = container_type()) : _container(std::move(ctnr)) {}

    explicit queue(const container_type& ctnr) : _container(ctnr) {}

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    explicit queue(const Alloc& alloc) : _container(alloc) {}

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    queue(const container_type& ctnr, const Alloc& alloc) : _container(ctnr, alloc) {}

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    queue(container_type&& ctnr, const Alloc& alloc) : _container(std::move(ctnr), alloc) {}

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    queue(const queue& other, const Alloc& alloc) : _container(other._container, alloc) {}

    template <class Alloc>
        requires std::uses_allocator_v<container_type, Alloc>
    queue(queue&& other, const Alloc& alloc) : _container(std::move(other._container), alloc) {}

    bool empty() const {
        return _container.empty();
    }

    size_type size() const {
        return _container.size();
    }

    reference front() {
        return _container.front();
    }

    const_reference front() const {
        return _container.front();
    }

    reference back() {
        return _container.back();
    }

    const_reference back() const {
        return _container.back();
    }

    void push(const value_type& val) {
        _container.push_back(val);
    }

    void push(value_type&& val) {
        _container.push_back(std::move(val));
    }

    template <class... Args>
    void emplace(Args&&... args) {
        _container.emplace_back(std::forward<Args>(args)...);
    }

    void pop() {
        _container.pop_front();
    }

    void swap(queue& other) noexcept(std::is_nothrow_swappable_v<container_type>) {
        using std::swap;
        swap(_container, other._container);
    }

   private:
    static_assert(std::is_same_v<T, value_type>, "T must match Container::value_type");
    container_type _container;
};
}  // namespace wind
