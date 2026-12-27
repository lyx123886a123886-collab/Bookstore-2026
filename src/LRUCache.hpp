#pragma once
#include <bits/stdc++.h>

template <typename Key, typename Value>
class LRUCache {
   private:
    using Entry = std::pair<Key, Value>;
    using Iterator = typename std::list<Entry>::iterator;

    std::size_t capacity_;
    std::size_t hits_ = 0, misses_ = 0;
    std::list<Entry> entries;  // front = most recently used
    std::unordered_map<Key, Iterator> index;

   public:
    explicit LRUCache(std::size_t capacity) : capacity_(capacity) {}
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    std::size_t size() const { return entries.size(); }
    std::size_t hits() const { return hits_; }
    std::size_t misses() const { return misses_; }

    bool get(const Key& key, Value& value) {
        auto pos = index.find(key);
        if (pos == index.end())
            return misses_++, false;
        Iterator it = pos->second;
        value = it->second;
        entries.splice(entries.begin(), entries, it);
        return hits_++, true;
    }

    void put(const Key& key, const Value& value) {
        auto pos = index.find(key);
        Iterator it;
        if (pos == index.end()) {
            entries.emplace_front(key, value);
            index.insert({key, entries.begin()});
        } else {
            it = pos->second;
            it->second = value;
            entries.splice(entries.begin(), entries, it);
        }
        if (size() > capacity_) {
            it = prev(entries.end());
            index.erase(it->first);
            entries.pop_back();
        }
    }

    void erase(const Key& key) {
        auto pos = index.find(key);
        if (pos == index.end())
            return;
        Iterator it = pos->second;
        index.erase(it->first);
        entries.erase(it);
    }

    void clear() {
        index.clear();
        entries.clear();
    }

    double hit_rate() const {
        if (!hits_)
            return 0.0;
        else
            return 1.0 * hits_ / (hits_ + misses_);
    }
};
