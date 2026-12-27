#include <iostream>
#include <string>

#include "Validator.hpp"

namespace {
struct Animal {
    virtual ~Animal() = default;
};
struct Cat : Animal {};
struct Dog : Animal {};
struct Puppy : Dog {};

int total = 0, failed = 0;

template <typename F>
void check(const char* name, bool should_throw, F run) {
    ++total;
    bool threw = false;
    try {
        run();
    } catch (...) {
        threw = true;
    }
    if (threw != should_throw) {
        ++failed;
        std::cerr << "[FAIL] " << name << (should_throw ? ": expected an exception" : ": unexpected exception") << '\n';
    }
}
}  // namespace

int main() {
    using std::string;

    check("inclusive bounds", false, [] { expect(4).ge(4).And.le(4).And.toBe(4); });
    check("below minimum", true, [] { expect(0).ge(1); });
    check("above maximum", true, [] { expect(11).le(10); });
    check("unequal", true, [] { expect(3).toBe(4); });
    check("excluded quantity", true, [] { expect(4).ge(1).And.le(10).but.Not().toBe(4); });
    check("persistent Not", false, [] { expect(3).Not().toBe(1).Or.toBe(2); });
    check("second exclusion", true, [] { expect(2).Not().toBe(1).Or.toBe(2); });
    check("double Not", false, [] { expect(3).Not().Not().toBe(3); });
    check("negated bounds", false, [] { expect(3).Not().ge(4).And.le(2); });

    check("one candidate", false, [] { expect(3).toBeOneOf(3); });
    check("one candidate missing", true, [] { expect(3).toBeOneOf(4); });
    for (double x : {1.0, 2.5, 3.0}) {
        check("mixed numeric types", false, [x] { expect(x).toBeOneOf(1, 2.5, 3LL); });
    }
    check("no candidate matches", true, [] { expect(4).toBeOneOf(1, 2.5, 3LL); });
    check("negate whole set", true, [] { expect(2).Not().toBeOneOf(1, 2, 3); });
    check("outside set", false, [] { expect(4).Not().toBeOneOf(1, 2, 3); });

    Puppy puppy;
    const Animal& animal = puppy;
    check("exact dynamic type", false, [&] { expect(animal).toBe<Puppy>(); });
    check("intermediate base", false, [&] { expect(animal).toBe<Dog>(); });
    check("wrong dynamic type", true, [&] { expect(animal).toBe<Cat>(); });
    check("negated type", false, [&] { expect(animal).Not().toBe<Cat>(); });

    check("repeated characters", false, [] { expect(string("1024.00")).toBeConsistedOf("42.01"); });
    check("missing character", true, [] { expect(string("abc")).toBeConsistedOf("ab"); });
    check("empty string", false, [] { expect(string("")).toBeConsistedOf(""); });
    check("negated character set", false, [] { expect(string("ab")).Not().toBeConsistedOf("a"); });
    check("decimal", false, [] { expect(string("12.34")).toMatch(R"([0-9]+\.[0-9]{2})"); });
    check("substring only", true, [] { expect(string("x123")).toMatch("[0-9]+"); });
    check("negated regex", true, [] { expect(string("123")).Not().toMatch("[0-9]+"); });
    check("empty regex match", false, [] { expect(string("")).toMatch("a*"); });
    check("wide strings", false, [] { expect(std::wstring(L"abc")).toBeConsistedOf(L"cba").And.toMatch(L"[a-z]+"); });

#ifdef TEST_BAD_TYPE
    expect(puppy).toBe<Cat>();
#endif
#ifdef TEST_EMPTY_SET
    expect(1).toBeOneOf();
#endif

    std::cout << total - failed << '/' << total << " passed\n";
    return failed == 0 ? 0 : 1;
}
/*
g++ -std=c++17 test_validator.cpp -o test_validator && ./test_validator
g++ -std=c++17 -DTEST_BAD_TYPE -fsyntax-only test_validator.cpp && ./test_validator
g++ -std=c++17 -DTEST_EMPTY_SET -fsyntax-only test_validator.cpp && ./test_validator

*/