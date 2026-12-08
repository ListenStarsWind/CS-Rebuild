#pragma once

#include <stack>
#include <string>
#include <vector>

inline bool is_operator(const std::string& token) {
    return token == "+" || token == "-" || token == "*" || token == "/";
}

// 调用方传入 +、-、*、/ 之一。
inline int precedence(const std::string& op) {
    return (op == "*" || op == "/") ? 2 : 1;
}

inline std::vector<std::string> infix_to_postfix(const std::vector<std::string>& tokens) {
    std::vector<std::string> output;
    std::stack<std::string> operators;

    for (const auto& token : tokens) {
        if (token == "(") {
            operators.push(token);
        } else if (token == ")") {
            // 输出这一层剩下的运算符，再移除对应的左括号。
            while (operators.top() != "(") {
                output.emplace_back(operators.top());
                operators.pop();
            }
            operators.pop();
        } else if (is_operator(token)) {
            // 优先级更高或同级的旧运算符先输出，左括号是本层边界。
            while (!operators.empty() && operators.top() != "(" &&
                   precedence(operators.top()) >= precedence(token)) {
                output.emplace_back(operators.top());
                operators.pop();
            }
            operators.emplace(token);
        } else {
            output.emplace_back(token);
        }
    }

    while (!operators.empty()) {
        output.emplace_back(operators.top());
        operators.pop();
    }

    return output;
}
