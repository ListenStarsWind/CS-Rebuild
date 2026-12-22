# C++ 类型体系

## 总论

在 C++ 中，我们可以从两个不同的角度去考察类型问题，一个是声明的角度，另一个是表达式的角度。

从声明的角度，我们所关心的是一个实体被声明为什么类型，我们将其称为声明类型。而从表达式的角度，除了需要考虑表达式本身所具有的类型之外，还需要考虑另外一个非常重要的属性，即值类别。

在绝大多数情况下，我们往往会将这几个概念混为一谈，因此平时很难察觉到它们之间的区别，只有在一些特殊场景下，才会出现一些令人感到奇怪的类型矛盾。在这里，我们就对此专门讨论一下。



## 声明类型

顾名思义，声明类型就是一个实体在声明时所具有的类型。对于一个普通变量而言，它的声明类型决定了该对象能够存储什么样的数据、如何解释这些数据，以及我们可以对其进行哪些操作。

当然，声明类型还可以是引用类型，此时它描述的就是一种引用关系。

例如

```cpp
int x = 0;  // 定义一个为 int 的变量, 并且用 0 对其进行初始化
int& r = x; // 定义一个 int& 的引用变量, 将 r 映射到 x 上
```



我们知道，机器在执行程序时并不需要通过我们在源代码中所使用的变量名来访问数据。对于存放在内存中的对象，机器可以通过地址找到它们；对于存放在寄存器中的数据，则可以直接通过寄存器进行操作。在我们当前的实验环境下，一个 `int` 占用四个字节。如果编译器选择在栈上存放这个对象，那么就需要为其分配四个字节的存储空间, 然后再将这个空间初始化为0, 这就是第一行的内容, 对于第二行, 之前我们的简单理解是底层建立一个指针, 指向 x, 但其实上, 这并非一个非常严谨的答案, 引用底层不一定完全是由指针实现的

### 关于引用底层的额外说明





这就回到我前一句话, 那就是"机器不在意所谓的变量名, 变量名只是为了对人有可读性才创造出来的, 机器在底层实际上要要么是直接进行地址操作, 要么是在寄存器里直接操作", 如果用汇编来看, 一个典型的场景就是在主函数 main 里定义一个变量, 在对这个变量进行引用



```cpp
void func(volatile int& n) {
    n = 0;
}

int main() {
    volatile int x = 0;
    volatile int& m = x;
    m = 42;
    func(x);
    return x;
}

```

由于这里的代码过于简单，如果开启编译器优化，编译器很容易直接推导出程序最终的返回值，从而省略中间的一系列操作，这显然不利于我们观察引用的底层实现。

因此，这里我特意使用了 `volatile`，使得编译器需要保留对 `x` 的这些读写操作。与此同时，编译器依然可以对引用的具体实现方式进行优化，而这恰好就是我们接下来想要观察的内容。



在本次 `-O0` 的实验中，我们可以看到，编译器确实采用了一种和指针非常相似的方式来实现引用，即额外使用八个字节保存被引用对象的地址，之后再通过这个地址访问被引用对象。

```bash
Process 1970240 launched: '/home/wind/CS-Rebuild/04-CPP-Language-Basics/C++的类型体系/build/main-debug' (x86_64)
Process 1970240 stopped
* thread #1, name = 'main-debug', stop reason = breakpoint 1.1
    frame #0: 0x000055555555515f main-debug`main at main.cpp:7:18
   4   	}
   5   	
   6   	int main() {
-> 7   	    volatile int x = 0;
   8   	    volatile int& m = x;
   9   	    m = 42;
   10  	    func(x);
(lldb) disassemble --frame
main-debug`main:
    0x555555555150 <+0>:  pushq  %rbp
    0x555555555151 <+1>:  movq   %rsp, %rbp
    0x555555555154 <+4>:  subq   $0x10, %rsp
    0x555555555158 <+8>:  movl   $0x0, -0x4(%rbp)
->  0x55555555515f <+15>: movl   $0x0, -0x8(%rbp)
    0x555555555166 <+22>: leaq   -0x8(%rbp), %rax
    0x55555555516a <+26>: movq   %rax, -0x10(%rbp)
    0x55555555516e <+30>: movq   -0x10(%rbp), %rax
    0x555555555172 <+34>: movl   $0x2a, (%rax)
    0x555555555178 <+40>: leaq   -0x8(%rbp), %rdi
    0x55555555517c <+44>: callq  0x555555555130 ; func at main.cpp:2
    0x555555555181 <+49>: movl   -0x8(%rbp), %eax
    0x555555555184 <+52>: addq   $0x10, %rsp
    0x555555555188 <+56>: popq   %rbp
    0x555555555189 <+57>: retq   
(lldb) 
main-debug │ main.cpp:7:18 │ breakpoint 1.1           
```



主要看这里



```bash
0x55555555515f <+15>: movl   $0x0, -0x8(%rbp)   # 此处以 rbp - 0x8 为起始地址, 占用其后四个字节, 存放 x , 并初始化为0
0x555555555166 <+22>: leaq   -0x8(%rbp), %rax	# 把 x 的起始地址计算出来, 放到寄存器 rax 里面
0x55555555516a <+26>: movq   %rax, -0x10(%rbp)	# 从 rbp - 0x10 开始，用 8 个字节保存 x 的地址
0x55555555516e <+30>: movq   -0x10(%rbp), %rax	# 把这个地址取出来, 再放到 rax 上
0x555555555172 <+34>: movl   $0x2a, (%rax)		# 地址解引用, 对其写入 2a 也就是 42
```



保存地址后、通过 m 写入 42 前，栈布局如下图所示。保存地址的 8 个字节从 rbp - 0x10 延伸到 rbp - 0x9，紧接着就是 x 的起始地址 rbp - 0x8。

![引用 m 保存的地址指向 x 的低地址边缘，两块空间紧邻](./reference-stack.dark.png)

开启 `-O2` 优化之后，由于编译器在编译期间就能够确定 `m` 所绑定的对象是 `x`，因此它完全可以直接操作 `x`，省去额外保存和读取地址的过程。

```bash
* thread #1, name = 'main-opt', stop reason = breakpoint 1.1
    frame #0: 0x0000555555555144 main-opt`main at main.cpp:7:18
   4   	}
   5   	
   6   	int main() {
-> 7   	    volatile int x = 0;
   8   	    volatile int& m = x;
   9   	    m = 42;
   10  	    func(x);
(lldb) disassemble --frame
main-opt`main:
    0x555555555140 <+0>:  pushq  %rbp
    0x555555555141 <+1>:  movq   %rsp, %rbp
->  0x555555555144 <+4>:  movl   $0x0, -0x4(%rbp)
    0x55555555514b <+11>: movl   $0x2a, -0x4(%rbp)
    0x555555555152 <+18>: movl   $0x0, -0x4(%rbp)
    0x555555555159 <+25>: movl   -0x4(%rbp), %eax
    0x55555555515c <+28>: popq   %rbp
    0x55555555515d <+29>: retq   
(lldb) 

```



注意这些



```bash
0x555555555144 <+4>:  movl   $0x0, -0x4(%rbp)		# 定义并初始化 x
0x55555555514b <+11>: movl   $0x2a, -0x4(%rbp)		# 对 x 写入 42
0x555555555152 <+18>: movl   $0x0, -0x4(%rbp)		# 对 func 内容进行了优化, (但我其实想进去), 直接对 x 写入 0, 不进入 func
```



这里我们就可以看到, 对于这种在编译期就可以完全确定的引用, 编译器会像真正使用映射本体那样, 直接拿本体的地址进行操作, 而不是找个地方放指针



接下来我要改一下 func, 和调用逻辑, 看看那种在编译期不能确定映射目标的情况, 对于这种情况, 由于具体映射目标是运行时才确定的, 所以他可能会采取之前那种在底层用指针方式实现引用的方式



```cpp
#include <iostream>

void func(volatile int& x) {
    x = 24;
}

int main() {
    volatile int m = 0;
    volatile int n = 42;
    int opt = 0;
    std::cin >> opt;
    switch (opt) {
        case 0:
            func(m);
            break;
        case 1:
            func(n);
            break;
    }
    return 0;
}

```





```bash
Process 2022533 stopped
* thread #1, name = 'main-opt', stop reason = step in
    frame #0: 0x0000555555555193 main-opt`func(x=<unavailable>) at main.cpp:4:7 [inlined]
   1   	#include <iostream>
   2   	
   3   	void func(volatile int& x) {
-> 4   	    x = 24;
   5   	}
   6   	
   7   	int main() {
(lldb) disassemble --frame
main-opt`main:
    0x555555555150 <+0>:  pushq  %rbp
    0x555555555151 <+1>:  movq   %rsp, %rbp
    0x555555555154 <+4>:  subq   $0x10, %rsp
    0x555555555158 <+8>:  movl   $0x0, -0xc(%rbp)
    0x55555555515f <+15>: movl   $0x2a, -0x8(%rbp)
    0x555555555166 <+22>: movl   $0x0, -0x4(%rbp)
    0x55555555516d <+29>: movq   0x2e64(%rip), %rdi
    0x555555555174 <+36>: leaq   -0x4(%rbp), %rsi
    0x555555555178 <+40>: callq  0x555555555030 ; symbol stub for: std::__1::basic_istream<char, std::__1::char_traits<char>>::operator>>(int&)
    0x55555555517d <+45>: movl   -0x4(%rbp), %eax
    0x555555555180 <+48>: testl  %eax, %eax
    0x555555555182 <+50>: je     0x55555555518f ; <+63> at main.cpp
    0x555555555184 <+52>: cmpl   $0x1, %eax
    0x555555555187 <+55>: jne    0x555555555199 ; <+73> at main.cpp:20:5
    0x555555555189 <+57>: leaq   -0x8(%rbp), %rax
    0x55555555518d <+61>: jmp    0x555555555193 ; <+67> [inlined] func(int volatile&) at main.cpp:4:7
    0x55555555518f <+63>: leaq   -0xc(%rbp), %rax
->  0x555555555193 <+67>: movl   $0x18, (%rax)
    0x555555555199 <+73>: xorl   %eax, %eax
    0x55555555519b <+75>: addq   $0x10, %rsp
    0x55555555519f <+79>: popq   %rbp
    0x5555555551a0 <+80>: retq   
(lldb) 

```

我们看几个关键的片段



```bash
# 如果输入0, 则将第一个候选对象的地址写入寄存器  rax
0x55555555518f <+63>: leaq   -0xc(%rbp), %rax
# 如果输入1, 则将第二个候选对象的地址写入寄存器
0x555555555189 <+57>: leaq   -0x8(%rbp), %rax
# 解引用 rax 地址, 写入 24
0x555555555193 <+67>: movl   $0x18, (%rax)
```



这里虽然我们没有直接看到在栈上找八个字节, 存目标地址的行为, 但这可能是被一并优化的结果, 最后目标的地址都会写入 rax, 之后直接拿 rax 解引用, 也就是我们所说的使用指针实现的情况, 先确定指向的目标的地址, 再解引用进行操作, 而不是像之前那种完全确定映射谁, 直接拿本体地址来操作--这也是很好理解, 毕竟在编译期我无法确定谁作为目标, 自然不知道用谁的本体, 不过其实上, 对于更高级别的优化, 也可能还有另一种思路, 那就是由于 func 是否简单, 编译器可能根本不进入改函数, 而是对于0分支, 直接对 m 写, 0 反之对于1 分支, 对 n 直接写0, 但那样就有些过头了, 我们就完全看不到这个引用的底层思路了.



通过上述几组实验，我们可以发现，引用在底层的实现方式其实并不固定。编译器可以在栈上额外开辟一块空间保存被引用对象的地址，也可以使用寄存器暂时保存这个地址，甚至可以直接操作被引用对象，完全省去额外保存地址的过程。

但是，无论编译器最终采用了哪一种实现方式，对于下面这段代码而言：

```
int x = 0;
int& r = x;
```

`x` 的声明类型始终是 `int`，`r` 的声明类型始终是 `int&`。

在 C++ 语言层面，我们只需要知道 `r` 是对 `x` 的一次再映射，至于编译器最终采用什么样的方式来实现这种映射，则属于具体实现的问题。

---





现在回到声明类型。对于前面这些显式指定了类型的变量而言，我们可以直接通过它们的声明来确定其声明类型。

除此之外，C++11 还提供了一个关键字 `decltype`，它具有两种不同的工作模式。

当它的操作数是一个没有额外添加圆括号的普通变量名，或者没有额外添加圆括号的类成员访问表达式时，`decltype` 就可以直接得到对应实体的声明类型。



```cpp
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

```



没有报错, 说明这些静态检查都是通过的



```bash
[wind@ubuntu-asus build]$ cmake --build .
[0/2] Re-checking globbed directories...
[4/4] Linking CXX executable main-debug-sanitize
[wind@ubuntu-asus build]$
```



## 表达式类型

相较于所谓的声明类型, 表达式类型更加侧重于描述我们以何种定位, 何种态度去使用变量



需要强调的是, 对原来的某个对象进行引用, 只是一种再映射的方式, 并不是一种使用, 因此, 表达式类型是必定不会是引用类型的, 这和声明类型是很不一样的, 声明类型可以为引用.



表达式类型分为两大类, 他们被分别称为 "左值" 和 "右值", "右值" 还可以往下细分, 分出 纯右值 和 将亡值 这两种, C++ 将这三种表达式类型的表示如下表所示



| 表达式的值类别    | `decltype` 得到的类型 |
| ----------------- | --------------------- |
| 左值（lvalue）    | `T&`                  |
| 将亡值（xvalue）  | `T&&`                 |
| 纯右值（prvalue） | `T`                   |

非常需要注意的是, 这里的 "&" 只是一种让标识符进行差异化的方式, 并没有什么 T&& 就是将亡值, T 是纯右值的意思, 此处的 "&" 不管是没有, 还是有一个两个, 都没有什么引用的意思, 而且引用起码也应该建立在声明类型上面, 表达式类型是没有引用的.



对于表达式类型, 必须要结合该对象的具体使用方式才能进行判断, 所以你不能拿一个 int , 问我表达式类型是什么, 光看 int , 我只能确定他的声明类型是 int , 具体表达式类型需要你把那个 int 对象的具体使用场景交给我看, 我才能进行判断





### 左值和右值到底是什么意思











```cpp
#include <type_traits>
#include <utility>

struct Counter {
    int value;
    mutable int reads;
};

int main() {
    int n = 1;
    int&& rref = 2;
    const int fixed = 3;
    volatile int observed = 4;
    const volatile int both = 5;
    constexpr int limit = 6;
    const Counter counter{7, 0};

    // 左值表达式得到 T&，保留类型中的 const 和 volatile
    static_assert(std::is_same_v<decltype((n)), int&>);
    static_assert(std::is_same_v<decltype((rref)), int&>);
    static_assert(std::is_same_v<decltype((fixed)), const int&>);
    static_assert(std::is_same_v<decltype((observed)), volatile int&>);
    static_assert(std::is_same_v<decltype((both)), const volatile int&>);
    static_assert(std::is_same_v<decltype((limit)), const int&>);

    // 通过 const 对象访问成员时，mutable 成员仍然可以修改
    static_assert(std::is_same_v<decltype((counter.value)), const int&>);
    static_assert(std::is_same_v<decltype((counter.reads)), int&>);

    // 将亡值表达式得到 T&&
    static_assert(std::is_same_v<decltype((std::move(n))), int&&>);
    static_assert(std::is_same_v<decltype((std::move(fixed))), const int&&>);

    // 整数加法的结果是 int 类型的纯右值
    static_assert(std::is_same_v<decltype((fixed + 1)), int>);
}
```

