#include "Parser.hpp"
#include <iostream>
#include <string>

int main() {
    std::string line;
    while (std::getline(std::cin, line)) {
        // TODO: 在这里调用你写的 Parser，观察原文、规范化文本和参数。
        std::cout << '[' << line << "]\n";
    }
}
