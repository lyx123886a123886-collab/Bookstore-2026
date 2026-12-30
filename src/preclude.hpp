#pragma once
#include <bits/stdc++.h>

inline std::string output_by_FEN(long long number, const int& see_flag = 0) {
    std::string str, flag = (number > 0) ? "+" : "-";
    number = std::abs(number);
    while (number) str.push_back('0' + number % 10), number /= 10;
    while (str.length() < 3) str.push_back('0');

    if (see_flag)
        str += flag;

    reverse(str.begin(), str.end());
    std::string ret(str.begin(), str.end() - 2);
    ret.push_back('.');
    ret += std::string(str.end() - 2, str.end());
    return ret;
}
inline long long str_to_num(const std::string& str) {
    // -1 :invalid input
    if (str.length() == 0 || str.length() > 18)
        return -1;
    long long x = 0;
    for (auto ch : str) {
        if (ch >= '0' && ch <= '9')
            x *= 10, x += ch - '0';
        else
            return -1;
    }
    return x;
}
inline long long input_FEN(const std::string& str) {
    if (str.empty() || str[0] == '.')
        return -1;  // invalid,such as: "","."
    int after_dot = -1;
    long long x = 0;
    for (auto ch : str) {
        if (ch >= '0' && ch <= '9') {
            x *= 10, x += ch - '0';
            if (after_dot != -1)
                ++after_dot;
            if (after_dot > 2)
                return -1;  // invalid
        } else if (ch == '.') {
            if (after_dot != -1)
                return -1;
            else
                after_dot = 0;
        } else
            return -1;
    }
    if (after_dot == 0)
        return -1;
    // such as : "123."
    if (after_dot == -1)
        after_dot = 0;
    while (after_dot < 2) after_dot++, x *= 10;
    return x;
}
inline std::string num_to_str(long long x) {
    if (!x)
        return "0";
    std::string str;
    while (x) str.push_back('0' + x % 10), x /= 10;
    reverse(str.begin(), str.end());
    return str;
}