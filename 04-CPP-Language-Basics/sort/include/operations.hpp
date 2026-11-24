#pragma once

namespace wind {
template <typename T>
struct less {
    bool operator()(const T& lhs, const T& rhs) const {
        return lhs < rhs;
    }
};

template <typename T>
struct greater {
    bool operator()(const T& lhs, const T& rhs) const {
        return rhs < lhs;
    }
};
}  // namespace wind