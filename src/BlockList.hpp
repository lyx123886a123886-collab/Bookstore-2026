#pragma once
#include <bits/stdc++.h>

#include <type_traits>

#include "LRUCache.hpp"
#include "MemoryRiver.hpp"

namespace BLOCKLIST {
using namespace std;
template <const int Maxlen = 64>
class BlockList {
   private:
    struct Node {
        char key[Maxlen + 1];
        int value;
        bool operator<(const Node& other) const {
            int cmp = strcmp(key, other.key);
            if (!cmp)
                return value < other.value;
            else
                return cmp < 0;
        }
        bool operator>(const Node& other) const {
            int cmp = strcmp(key, other.key);
            if (!cmp)
                return value > other.value;
            else
                return cmp > 0;
        }
        bool operator==(const Node& other) const { return strcmp(key, other.key) == 0 && value == other.value; }
        bool same_key(const Node& other) const { return strcmp(key, other.key) == 0; }
        Node() = default;
        Node(const string& _key, const int& _value) : value(_value) { strcpy(key, _key.c_str()); }
    };

    static constexpr int B = 255;
    struct Blockinfo {
        int size;
        int offset;
        Node max_value;
    };
    using Block = array<Node, B * 2 + 1>;

    const size_t cache_capacity;
    LRUCache<int, Block> cache;
    size_t block_reads = 0;

    MemoryRiver<Block, 0> data_river;
    void read_block(Block& block, int offset) {
        if (!cache_capacity || !cache.get(offset, block)) {
            ++block_reads;
            data_river.read(block, offset);
            if (cache_capacity) cache.put(offset, block);
        }
    }
    void update_block(Block& block, int offset) {
        data_river.update(block, offset);
        if (cache_capacity) cache.put(offset, block);
    }
    int write_block(Block& block) {
        int offset = data_river.write(block);
        if (cache_capacity) cache.put(offset, block);
        return offset;
    }
    void delete_block(int offset) {
        cache.erase(offset);
        data_river.Delete(offset);
    }

    MemoryRiver<Blockinfo, 1> info_river;
    vector<Blockinfo> info;
    bool split(int block_id, Block& data) {
        if (info[block_id].size < B * 2)
            return false;

        {
            using namespace std;
            assert(info[block_id].size == B * 2);
        }

        Block data_L{}, data_R{};
        copy(data.begin(), data.begin() + B, data_L.begin());
        copy(data.begin() + B, data.begin() + B * 2, data_R.begin());
        Blockinfo info_L, info_R;
        info_L = {B, info[block_id].offset, data_L[B - 1]};
        // data_river.update(data_L, info_L.offset);
        update_block(data_L, info_L.offset);
        info_R = {B, /*data_river.write(data_R)*/ write_block(data_R), data_R[B - 1]};

        info[block_id] = info_L;
        info.insert(info.begin() + block_id + 1, info_R);
        return true;
    }
    bool merge(int block_id, Block& data, int from) {  // 0:left 1:right
        if (block_id < 0 || block_id + 1 >= info.size() || info[block_id].size + info[block_id + 1].size > B)
            return false;

        Block data_L{}, data_R{};
        if (from == 0)
            data_L = data;
        else
            // data_river.read(data_L, info[block_id].offset);
            read_block(data_L, info[block_id].offset);
        if (from == 1)
            data_R = data;
        else
            // data_river.read(data_R, info[block_id + 1].offset);
            read_block(data_R, info[block_id + 1].offset);
        Blockinfo info_L = info[block_id], info_R = info[block_id + 1];
        copy(data_L.begin(), data_L.begin() + info_L.size, data.begin());
        copy(data_R.begin(), data_R.begin() + info_R.size, data.begin() + info_L.size);
        Blockinfo new_info{info_L.size + info_R.size, info_L.offset, data[info_L.size + info_R.size - 1]};

        // data_river.update(data, new_info.offset);
        update_block(data, new_info.offset);
        // data_river.Delete(info_L.offset ^ info_R.offset ^ new_info.offset);
        delete_block(info_L.offset ^ info_R.offset ^ new_info.offset);

        info[block_id] = new_info;
        info.erase(info.begin() + block_id + 1);
        return true;
    }

   public:
    size_t cache_hits() const { return cache.hits(); }
    size_t file_reads() const { return block_reads; }

    explicit BlockList(const string& file_name, size_t capacity = 32)
        : cache_capacity(capacity), cache(capacity), data_river("data_" + file_name), info_river("info_" + file_name) {
        int total_len;
        info_river.get_info(total_len, 1);

        info.resize(total_len);
        info_river.read(info.data(), info_river.begin(), total_len);
    }
    ~BlockList() {
        int total_len = info.size();
        info_river.write_info(total_len, 1);

        info_river.update(info.data(), info_river.begin(), total_len);
    }
    void insert(const string& key, const int& value) {
        Node node(key, value);
        if (info.empty()) {
            Block data{node};
            info.push_back({1, /*data_river.write(data)*/ write_block(data), node});
            return;
        }
        int block_id = lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();
        if (block_id == info.size())
            block_id--;

        auto& [size, offset, max_value] = info[block_id];

        Block data{};
        // data_river.read(data, offset);
        read_block(data, offset);
        int pos = lower_bound(data.begin(), data.begin() + size, node) - data.begin();  //[0,pos-1]: keep stationary //[pos,size-1]: -> [pos+1,size]
        if (pos < size && data[pos] == node)
            return;
        move_backward(data.begin() + pos, data.begin() + size, data.begin() + size + 1);
        data[pos] = node;

        max_value = data[size];
        size++;

        if (!split(block_id, data))
            // data_river.update(data, offset);
            update_block(data, offset);
    }
    int erase(const string& key, const int& value) {  // return -1:means unfound //  return 0:means found
        Node node(key, value);
        int block_id = lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();
        if (block_id == info.size())
            return -1;

        auto& [size, offset, max_value] = info[block_id];

        Block data{};
        // data_river.read(data, offset);
        read_block(data, offset);
        int pos = lower_bound(data.begin(), data.begin() + size, node) - data.begin();  //[0,pos-1]: keep stationary //[pos,size-1]: -> [pos+1,size]
        if (!(pos < size && data[pos] == node))
            return -1;
        move(data.begin() + pos + 1, data.begin() + size, data.begin() + pos);

        if (--size)
            max_value = data[size - 1];

        if (!size) {
            // data_river.Delete(info[block_id].offset);
            delete_block(info[block_id].offset);
            info.erase(info.begin() + block_id);
            return 0;
        }
        if (!(merge(block_id, data, 0) || merge(block_id - 1, data, 1)))
            // data_river.update(data, offset);
            update_block(data, offset);

        return 0;
    }
    vector<int> find(const string& key) {
        Node node(key, -1);
        int block_id = lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();

        vector<int> ret{};

        while (block_id < info.size()) {
            auto& [size, offset, max_value] = info[block_id];
            Block data{};
            // data_river.read(data, offset);
            read_block(data, offset);
            int idx = lower_bound(data.begin(), data.begin() + size, node) - data.begin();
            while (idx < size && data[idx].same_key(node)) ret.push_back(data[idx++].value);
            if (idx != size)
                break;
            else
                block_id++;
        }
        return ret;
    }
    vector<int> show_all() {
        vector<int> ret;
        for (auto& [size, offset, max_value] : info) {
            Block data{};
            // data_river.read(data, offset);
            read_block(data, offset);
            for (int idx = 0; idx < size; ++idx) ret.push_back(data[idx].value);
        }
        return ret;
    }
};
}  // namespace BLOCKLIST
using BLOCKLIST::BlockList;
