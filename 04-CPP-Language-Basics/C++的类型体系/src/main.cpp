using Array = int[5];

[[clang::noinline]]
int range_sum(const Array& arr) {
    int sum = 0;
    for (int e : arr) {
        sum += e;
    }
    return sum;
}

[[clang::noinline]]
int pointer_sum(const Array& arr) {
    int sum = 0;
    for (const int* p = arr; p != arr + 5; ++p) {
        sum += *p;
    }
    return sum;
}

int main() {
    Array m = {1, 3, 5, 7, 9};
    Array n = {2, 4, 6, 8, 10};
    volatile auto x = range_sum(m);
    volatile auto y = pointer_sum(n);
    return 0;
}
