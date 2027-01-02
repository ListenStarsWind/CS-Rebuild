#include <iostream>
#include <string>

using namespace std;

class Person {
   protected:
    string _name;
};

class Student : private Person {
   public:
    void Test(Person& p, Student& s) {
        _name = "Alice";    // 正确
        s._name = "Bob";    // 正确
        // p._name = "Peter";  // 错误
    }
};

int main() {
    Student s;

    return 0;
}
