#include <algorithm>
#include <cstddef>
#include <iostream>

class Buffer {
   private:
    static constexpr std::size_t N = 1024;
    int* _data;

   public:
    explicit Buffer(int value) : _data(new int[N]) {
        std::fill_n(_data, N, value);

        std::cout << "Construct: " << this << "  data: " << _data << '\n';
    }

    Buffer(const Buffer& other) : _data(new int[N]) {
        std::copy_n(other._data, N, _data);

        std::cout << "Copy construct: " << this << "  data: " << _data << "  from: " << &other
                  << '\n';
    }

    Buffer& operator=(const Buffer& other) {
        if (this != &other) {
            std::copy_n(other._data, N, _data);
        }

        std::cout << "Copy assign: " << this << "  data: " << _data << "  from: " << &other << '\n';

        return *this;
    }

    ~Buffer() {
        std::cout << "Destruct: " << this << "  data: " << _data << '\n';

        delete[] _data;
    }
};

Buffer makeBuffer() {
    Buffer temp(20);

    return temp;
}

int main() {
    Buffer target(10);

    target = makeBuffer();

    return 0;
}
