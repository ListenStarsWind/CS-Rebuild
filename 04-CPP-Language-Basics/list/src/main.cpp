#include <iostream>
#include <list>

#include "allocator.hpp"

template <typename T>
using list = std::list<T, wind::allocator<T>>;

int main() {
    list<int> lt;
    lt.push_back(5);
    lt.push_back(4);
    lt.push_back(3);
    lt.push_back(2);
    lt.push_back(1);

    auto cmp = std::greater<int>();
    lt.sort(cmp);

    for (const auto& e : lt) {
        std::cout << e << " ";
    }
    std::cout << std::endl;

    return 0;
}
