#include <bits/stdc++.h>
#pragma once
template <typename T>
class Validator {
   private:
    const T& value;
    bool negated;

   public:
    Validator &And, &Or, &but;
    Validator(const T& x) : value(x), negated(false), And(*this), Or(*this), but(*this) {}
    Validator(const Validator& other) = delete;

    Validator& ge(const T& x) {
        bool Type = (value >= x) ^ negated;
        if (!Type)
            throw std::exception();
        return *this;
    }
    Validator& le(const T& x) {
        bool Type = (value <= x) ^ negated;
        if (!Type)
            throw std::exception();
        return *this;
    }
    Validator& toBe(const T& x) {
        bool Type = (value == x) ^ negated;
        if (!Type)
            throw std::exception();
        return *this;
    }
    Validator& Not() {
        negated ^= 1;
        return *this;
    }
    template <class first_type, class... type>
    Validator& toBeOneOf(const first_type& first_arg, const type&... args) {
        bool Type = ((value == args) || ...);
        Type |= (value == first_arg);
        Type ^= negated;
        if (!Type)
            throw std::exception();
        return *this;
    }
    template <typename U>
    Validator& toBe() {
        // ...
        static_assert(std::is_base_of_v<T, U>);   // x(value)的静态类型(T)是U的基类
        auto p = dynamic_cast<const U*>(&value);  // x(value)能否转化成一个U //注意，这里判断要把const加上去，dynamic_cast这里类型是包含const的
        bool Type = (p != nullptr) ^ negated;
        if (!Type)
            throw std::exception();
        return *this;
    }
    Validator& toBeConsistedOf(const T& chars) {
        bool Type = true;
        for (auto ch : value) Type &= chars.find(ch) != T::npos;
        Type ^= negated;
        if (!Type)
            throw std::exception();
        return *this;
    }
    Validator& toMatch(const T& str) {
        using charT = typename T::value_type;
        std::basic_regex<charT> pattern(str);
        bool Type = std::regex_match(value, pattern) ^ negated;
        if (!Type)
            throw std::exception();
        return *this;
    }
};

template <class T>
Validator<T> expect(const T& value) {
    return Validator<T>(value);
}