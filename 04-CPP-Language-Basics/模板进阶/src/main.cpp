#include <array>
#include <cstddef>
#include <iostream>

int main() {
    std::array<int, 5> a{1, 2, 3, 4, 5};
    for (size_t i = 0; i < 5; ++i) {
        std::cout << a[i] << " ";
    }
    std::cout << std::endl;
    return 0;
}
