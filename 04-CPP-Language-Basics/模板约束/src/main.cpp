#include <iostream>

struct Date {
    int year;
    int month;
    int day;
};

template <class T>
    requires requires(const T& a, const T& b) { std::cout << (a + b); }
void print_sum(const T& left, const T& right) {
    std::cout << left + right << '\n';
}

void print_sum(...) {
    std::cout << "不支持该运算\n";
}
int main() {
    Date d1{2025, 1, 1};
    Date d2{2026, 1, 1};

    print_sum(d1, d2);
    return 0;
}
