#include <iostream>

template<class... Args>
void func(Args... args) {
    std::cout << sizeof...(args) << '\n';
}

void f(int a){
    std::cout<<a<<" ";
}

int main() {
    func();
    func(10);
    func(10, 3.14);
    func(10, 3.14, 'a');

    f(1), f(2);

    return 0;
}
