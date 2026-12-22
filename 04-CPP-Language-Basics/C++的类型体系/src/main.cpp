#include <type_traits>

struct Point {
    int x;
};

int main() {
    int value = 42;
    double number = 3.14;
    int& ref = value;
    int&& rref = 7;
    int* ptr = &value;
    int array[3] = {1, 2, 3};
    Point point{10};

    static_assert(std::is_same_v<decltype(value), int>);
    static_assert(std::is_same_v<decltype(number), double>);
    static_assert(std::is_same_v<decltype(ref), int&>);
    static_assert(std::is_same_v<decltype(rref), int&&>);
    static_assert(std::is_same_v<decltype(ptr), int*>);
    static_assert(std::is_same_v<decltype(array), int[3]>);
    static_assert(std::is_same_v<decltype(point), Point>);
    static_assert(std::is_same_v<decltype(point.x), int>);

    return 0;
}
