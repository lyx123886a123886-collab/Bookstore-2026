#include <bits/stdc++.h>

#include <type_traits>

#include "MemoryRiver.hpp"

const int B = 2;
struct Node {
    char key[65];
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
};
/*
blocklist规则：
相邻size加起来<=B就合并
size>=2*B就就分裂（两个B）
可能需要单独处理空块？
空间回收：凡是涉及删除的地方，先把空间回收写上（后面补river的实现）

处理原则：只有两个数据需要更新
(1)block是临时的，要写进磁盘。
(2)info需要在内存里面改

*/
struct Block {
    int size;
    int next;
    Node a[B * 2];
};

struct Blockinfo {
    int size;
    int offset;
    Node max_value;
};

class BlockList {
   private:
    MemoryRiver<Block, 2> river;
    std::vector<Blockinfo> directory;
    int head;
    void split(int block_id) {
        if (directory[block_id].size < B * 2)
            return;
        // TODO
    }

   public:
    void insert(const Node& node) {
        if (head == -1) {
            Block data{1, -1, {node}};
            Blockinfo info{1, river.write(data), node};
            directory.push_back(info);
            head = info.offset;
            river.write_info(head, 1);
            return;
        }
        int block_id = std::lower_bound(directory.begin(), directory.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - directory.begin();
        if (block_id == directory.size())
            block_id--;

        Blockinfo& info = directory[block_id];

        Block data;
        river.read(data, info.offset);
        int pos = std::lower_bound(data.a, data.a + data.size, node) - data.a;  //[0,pos-1]: keep stationary //[pos,size-1]: -> [pos+1,size]
        std::move_backward(data.a + pos, data.a + data.size, data.a + data.size + 1);
        data.a[pos] = node;
        data.size++;
        river.update(data, info.offset);

        info.max_value = data.a[data.size - 1];
        info.size = data.size;

        return split(block_id);
    }
    int erase(const Node& node) {  // return -1:means unfound //  return 0:means found
        int block_id = std::lower_bound(directory.begin(), directory.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - directory.begin();
        if (block_id == directory.size())
            return -1;

        Blockinfo& info = directory[block_id];

        Block data;
        river.read(data, info.offset);
        int pos = std::lower_bound(data.a, data.a + data.size, node) - data.a;  //[0,pos-1]: keep stationary //[pos,size-1]: -> [pos+1,size]
        if (!(pos < data.size && data.a[pos] == node))
            return -1;
        std::move(data.a + pos + 1, data.a + data.size, data.a + pos);
        data.size--;
        river.update(data, info.offset);

        if (data.size)
            info.max_value = data.a[data.size - 1];
        info.size--;

        if (!data.size) {
            directory.erase(directory.begin() + block_id);
                }
    }
    void find(const Node& node) {}
};

int main() {
    std::cerr << "*" << std::endl;
    return 0;
}