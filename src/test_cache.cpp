#include <cmath>
#include <iostream>
#include <string>

#include "LRUCache.hpp"

namespace {
int total = 0, failed = 0;

void check(bool ok, const char* name) {
    ++total;
    if (!ok) {
        ++failed;
        std::cerr << "[FAIL] " << name << '\n';
    }
}

void basic() {
    LRUCache<int, int> c(2);
    int x = -1;
    check(c.size() == 0 && c.hits() == 0 && c.misses() == 0 && c.hit_rate() == 0, "initial state");
    check(!c.get(1, x) && x == -1, "miss preserves output");
    c.put(1, 10);
    check(c.size() == 1 && c.get(1, x) && x == 10, "insert and read");
    x = 0;
    check(c.get(1, x) && x == 10, "read front again");
    check(c.hits() == 2 && c.misses() == 1, "only get updates counters");
    check(std::abs(c.hit_rate() - 2.0 / 3) < 1e-9, "fractional hit rate");
}

void eviction() {
    LRUCache<int, int> c(3);
    int x = 0;
    c.put(1, 10);
    c.put(2, 20);
    c.put(3, 30);
    check(c.get(1, x) && x == 10, "touch oldest");
    c.put(4, 40);  // 4, 1, 3
    check(c.size() == 3 && !c.get(2, x), "evict 2 after touching 1");
    c.put(3, 33);  // 3, 4, 1
    check(c.size() == 3, "overwrite at capacity");
    c.put(5, 50);  // 5, 3, 4
    check(!c.get(1, x), "overwrite refreshes recency");
    check(c.get(3, x) && x == 33, "updated value survives");
    check(c.get(4, x) && x == 40, "other entry survives");
    check(c.get(5, x) && x == 50, "newest insert survives");
}

void removal() {
    LRUCache<int, int> c(2);
    int x = 0;
    c.put(1, 10);
    c.put(2, 20);
    c.erase(99);
    check(c.size() == 2, "erase absent key");
    c.erase(1);
    check(c.size() == 1 && !c.get(1, x), "erase existing key");
    check(c.get(2, x) && x == 20, "erase preserves neighbor");
    c.clear();
    check(c.size() == 0 && c.hits() == 1 && c.misses() == 1, "clear keeps counters");
    check(!c.get(2, x), "clear removes index");
    c.put(2, 200);
    check(c.get(2, x) && x == 200, "reuse after clear");
}

void boundaries() {
    LRUCache<int, int> off(0);
    int x = 0;
    off.put(1, 10);
    check(off.size() == 0 && !off.get(1, x) && off.misses() == 1, "disabled cache");

    LRUCache<std::string, std::string> one(1);
    std::string s;
    one.put("a", "old");
    one.put("a", "new");
    check(one.size() == 1 && one.get("a", s) && s == "new", "string overwrite");
    one.put("b", "next");
    check(!one.get("a", s) && one.get("b", s) && s == "next", "capacity one");
}
}  // namespace

int main() {
    basic();
    eviction();
    removal();
    boundaries();
    std::cout << total - failed << '/' << total << " passed\n";
    return failed == 0 ? 0 : 1;
}

/*
g++ -std=c++17 -Wall -Wextra -D_GLIBCXX_DEBUG test_cache.cpp -o test_cache
./test_cache
*/