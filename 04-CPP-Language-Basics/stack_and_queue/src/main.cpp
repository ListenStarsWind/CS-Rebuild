#include <iostream>
#include <string>
#include <vector>

#include "infix_to_postfix.hpp"

int main() {
    const std::vector<std::string> tokens = {"2", "*", "(", "3", "+", "(", "4", "-", "1", ")", ")"};

    const auto postfix = infix_to_postfix(tokens);

    std::cout << "实际输出：";
    for (const auto& token : postfix) {
        std::cout << ' ' << token;
    }

    std::cout << "\n预期输出： 1 2 3 * + 4 -\n";

    return 0;
}
