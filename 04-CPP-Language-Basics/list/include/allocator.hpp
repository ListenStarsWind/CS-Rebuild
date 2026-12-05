#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace wind {

// 在存在自定义指针的情况下, 空间配置器统一使用自定义指针作为对外接口
// 目前不存在直接从 T 萃取自定义指针的方式, 因此这里使用了第二缺省模板参数
template <class T, class Pointer = T*>
class allocator {
   public:
    using value_type = T;  // 核心数据类型
    using pointer = Pointer;
    using const_pointer = typename std::pointer_traits<pointer>::template rebind<
        const value_type>;                                                  // 重绑定为常类型,
                                                                            // 支持自定义指针
    using difference_type = std::pointer_traits<pointer>::difference_type;  // 元素差值类型
    using size_type = std::make_unsigned_t<difference_type>;                // 元素个数类型
    using byte_size_type = std::size_t;                                     // 字节数类型

    template <class U,
              class OtherPointer = typename std::pointer_traits<pointer>::template rebind<U>>
    struct rebind {
        using other = allocator<U, OtherPointer>;
    };

   private:
    using raw_pointer = value_type*;  // 原生指针类型

   private:
    // byte_size_type 是向空间申请接口请求空间的参数类型, 因此需要确保元素饿个数不会超出改范围
    // 由于不清楚 byte_size_type 和最大元素数目类型 size_type 本身的大小关系, 所以这里选其中较小的
    static constexpr size_type max_element_count = static_cast<size_type>(
        std::min<byte_size_type>(std::numeric_limits<size_type>::max(),
                                 std::numeric_limits<byte_size_type>::max() / sizeof(T)));

   private:
    // 支持直接用原生指针作为参数构造自定义指针, 则直接以此构造返回
    // 否则使用较为危险的, 可能要求对象确实构造的到 pointer_to 方案
    static pointer from_raw(raw_pointer raw) {
        if constexpr (std::constructible_from<pointer, raw_pointer>) {
            return pointer(raw);  // 对 T* 和支持 T* 构造的花式指针都安全，不解引用
        } else {
            return std::pointer_traits<pointer>::pointer_to(*raw);
        }
    }

   public:
    allocator() noexcept = default;

    template <class U, class OtherPointer>
        requires(!std::same_as<allocator<T, Pointer>, allocator<U, OtherPointer>>)
    allocator(const allocator<U, OtherPointer>&) noexcept {}

   public:
    [[nodiscard]]
    // 只申请空间, 不实际构造对象本身
    pointer allocate(size_type n) {
        if (n > max_element_count) {
            throw std::bad_array_new_length{};
        }

        raw_pointer ptr = nullptr;
        const byte_size_type bytes = static_cast<byte_size_type>(n) * sizeof(T);

        if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
            ptr = static_cast<T*>(::operator new(bytes, std::align_val_t{alignof(T)}));
        } else {
            ptr = static_cast<T*>(::operator new(bytes));
        }
        return from_raw(ptr);
    }

    void deallocate(pointer p, [[maybe_unused]] size_type n) noexcept {
        // 将统一对外的自定义指针转为原生指针
        raw_pointer raw = std::to_address(p);

        // 归还原来的分配地址，不通过这个指针访问对象。
        void* storage = const_cast<std::remove_cv_t<T>*>(raw);

        // 释放方式和 allocate 保持一致。
        if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
            ::operator delete(storage, std::align_val_t{alignof(T)});
        } else {
            ::operator delete(storage);
        }
    }

    size_type max_size() const noexcept {
        return max_element_count;
    }

    template <class Ptr, class... Args>
    void construct(Ptr p, Args&&... args) {
        std::construct_at(std::to_address(p), std::forward<Args>(args)...);
    }

    template <class Ptr>
    void destroy(Ptr p) {
        std::destroy_at(std::to_address(p));
    }

    allocator select_on_container_copy_construction() const noexcept {
        return *this;
    }

   public:
    template <class U, class OtherPointer>
    [[nodiscard]]
    constexpr bool operator==(const allocator<U, OtherPointer>&) const noexcept {
        return true;
    }
};

}  // namespace wind
