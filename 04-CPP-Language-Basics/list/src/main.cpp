#include <iostream>
#include <list>

#include "allocator.hpp"

template <typename T>
using list = std::list<T, wind::allocator<T>>;

std::ostream& operator<<(std::ostream& out, const list<int>& obj) {
    for (auto e : obj) {
        out << e << " ";
    }
    out << std::endl;
    return out;
}

int main() {
    list<int> l1{1, 2, 3, 4, 5};
    list<int> l2{10, 20, 30, 40, 50};

    l1.splice(++l1.begin(), l2, ++l2.begin());
    std::cout << "list1# ";
    std::cout << l1;
    std::cout << "list2# ";
    std::cout << l2;

    l1.splice(++l1.begin(), l2, ++l2.begin(), --l2.end());
    std::cout << "list1# ";
    std::cout << l1;
    std::cout << "list2# ";
    std::cout << l2;

    l1.splice(++l1.begin(), l2);
    std::cout << "list1# ";
    std::cout << l1;
    std::cout << "list2# ";
    std::cout << l2;

    return 0;
}
