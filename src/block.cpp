#include <bits/stdc++.h>

#include <type_traits>

// #include "MemoryRiver.hpp"
/*
我的想法是：
双文件
一个文件存数据
一个文件存索引
所以river需要魔改一下，需要支持批量写入和批量写出
并且，我还需要改变一下文件打开/关闭的顺序
*/
#ifndef BPT_MEMORYRIVER_HPP
#define BPT_MEMORYRIVER_HPP

#include <filesystem>
#include <fstream>

using std::fstream;
using std::ifstream;
using std::ofstream;
using std::string;

template <class T, int info_len = 2>
class MemoryRiver {
   private:
    fstream file;
    string file_name;
    int sizeofT = sizeof(T);

   public:
    MemoryRiver() = default;

    void initialise(string FN = "") {
        if (file.is_open())
            file.close();
        if (FN != "")
            file_name = FN;
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary | std::ios::trunc);
        int tmp = 0;
        for (int i = 0; i < info_len; ++i) file.write(reinterpret_cast<char*>(&tmp), sizeof(int));
    }

    MemoryRiver(const string& file_name) : file_name(file_name) {
        if (!std::filesystem::exists(file_name)) {
            initialise();
        } else {
            file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        }
    }

    ~MemoryRiver() { file.close(); }

    // 读出第n个int的值赋给tmp，1_base
    void get_info(int& tmp, int n) {
        if (n < 1 || n > info_len)
            return;

        file.seekg((n - 1) * sizeof(int));
        char* bytes = reinterpret_cast<char*>(&tmp);
        file.read(bytes, sizeof(int));
    }

    // 将tmp写入第n个int的位置，1_base
    void write_info(int tmp, int n) {
        if (n < 1 || n > info_len)
            return;

        file.seekp((n - 1) * sizeof(int));
        char* bytes = reinterpret_cast<char*>(&tmp);
        file.write(bytes, sizeof(int));
    }

    int begin() { return sizeof(int) * info_len; }

    // 在文件合适位置写入类对象t，并返回写入的位置索引index
    // 位置索引意味着当输入正确的位置索引index，在以下三个函数中都能顺利的找到目标对象进行操作
    // 位置索引index可以取为对象写入的起始位置
    int write(T& t) {
        char* bytes = reinterpret_cast<char*>(&t);
        file.seekp(0, std::ios::end);
        int ret = file.tellp();
        file.write(bytes, sizeofT);
        return ret;
    }

    // 用t的值更新位置索引index对应的对象，保证调用的index都是由write函数产生
    void update(T& t, const int index) {
        char* bytes = reinterpret_cast<char*>(&t);
        file.seekp(index);
        file.write(bytes, sizeofT);
        return;
    }
    void update(T* t, const int index, const int count) {
        char* bytes = reinterpret_cast<char*>(t);
        file.seekp(index);
        file.write(bytes, sizeofT * count);
        return;
    }

    // 读出位置索引index对应的T对象的值并赋值给t，保证调用的index都是由write函数产生
    void read(T& t, const int index) {
        char* bytes = reinterpret_cast<char*>(&t);
        file.seekg(index);
        file.read(bytes, sizeofT);
        return;
    }
    void read(T* t, const int index, const int count) {
        char* bytes = reinterpret_cast<char*>(t);
        file.seekg(index);
        file.read(bytes, sizeofT * count);
        return;
    }

    // 删除位置索引index对应的对象(不涉及空间回收时，可忽略此函数)，保证调用的index都是由write函数产生
    void Delete(int index) {}  //
};

#endif  // BPT_MEMORYRIVER_HPP

const int B = 255;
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
    bool same_key(const Node& other) const { return strcmp(key, other.key) == 0; }
};
/*
algorithm:
相邻size加起来<=B就合并
size>=2*B就就分裂（两个B）
可能需要单独处理空块？
空间回收：凡是涉及删除的地方，先把空间回收写上（后面补river的实现）

实现：双文件
data_river里面只有数据
info_river里面：第一个int是总长度 。 剩下的存{size,offset,max_value}

构建：加载infos
析构：写入infos
中间过程：不动infos，只动data

*/
using Block = std::array<Node, B * 2 + 1>;

struct Blockinfo {
    int size;
    int offset;
    Node max_value;
};

class BlockList {
   private:
    MemoryRiver<Block, 0> data_river;
    MemoryRiver<Blockinfo, 1> info_river;
    std::vector<Blockinfo> info;
    bool split(int block_id, Block& data) {
        if (info[block_id].size < B * 2)
            return false;

        {
            using namespace std;
            assert(info[block_id].size == B * 2);
        }

        Block data_L{}, data_R{};
        std::copy(data.begin(), data.begin() + B, data_L.begin());
        std::copy(data.begin() + B, data.begin() + B * 2, data_R.begin());
        Blockinfo info_L, info_R;
        info_L = {B, info[block_id].offset, data_L[B - 1]};
        data_river.update(data_L, info_L.offset);
        info_R = {B, data_river.write(data_R), data_R[B - 1]};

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
            data_river.read(data_L, info[block_id].offset);
        if (from == 1)
            data_R = data;
        else
            data_river.read(data_R, info[block_id + 1].offset);
        Blockinfo info_L = info[block_id], info_R = info[block_id + 1];
        std::copy(data_L.begin(), data_L.begin() + info_L.size, data.begin());
        std::copy(data_R.begin(), data_R.begin() + info_R.size, data.begin() + info_L.size);
        Blockinfo new_info{info_L.size + info_R.size, info_L.offset, data[info_L.size + info_R.size - 1]};

        data_river.update(data, new_info.offset);
        data_river.Delete(info_L.offset ^ info_R.offset ^ new_info.offset);

        info[block_id] = new_info;
        info.erase(info.begin() + block_id + 1);
        return true;
    }

   public:
    BlockList(const string& data_file_name, const string& info_file_name) : data_river(data_file_name), info_river(info_file_name) {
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
    void insert(const Node& node) {
        if (info.empty()) {
            Block data{node};
            info.push_back({1, data_river.write(data), node});
            return;
        }
        int block_id = std::lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();
        if (block_id == info.size())
            block_id--;

        auto& [size, offset, max_value] = info[block_id];

        Block data{};
        data_river.read(data, offset);
        int pos = std::lower_bound(data.begin(), data.begin() + size, node) - data.begin();  //[0,pos-1]: keep stationary //[pos,size-1]: -> [pos+1,size]
        if (pos < size && data[pos] == node)
            return;
        std::move_backward(data.begin() + pos, data.begin() + size, data.begin() + size + 1);
        data[pos] = node;

        max_value = data[size];
        size++;

        if (!split(block_id, data))
            data_river.update(data, offset);
    }
    int erase(const Node& node) {  // return -1:means unfound //  return 0:means found
        int block_id = std::lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();
        if (block_id == info.size())
            return -1;

        auto& [size, offset, max_value] = info[block_id];

        Block data{};
        data_river.read(data, offset);
        int pos = std::lower_bound(data.begin(), data.begin() + size, node) - data.begin();  //[0,pos-1]: keep stationary //[pos,size-1]: -> [pos+1,size]
        if (!(pos < size && data[pos] == node))
            return -1;
        std::move(data.begin() + pos + 1, data.begin() + size, data.begin() + pos);

        if (--size)
            max_value = data[size - 1];

        if (!size) {
            data_river.Delete(info[block_id].offset);
            info.erase(info.begin() + block_id);
            return 0;
        }
        if (!(merge(block_id, data, 0) || merge(block_id - 1, data, 1)))
            data_river.update(data, offset);

        return 0;
    }
    std::vector<int> show(const char key[]) {
        Node node;
        std::strcpy(node.key, key);
        node.value = -1;  //!
        int block_id = std::lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();

        std::vector<int> ret{};

        while (block_id < info.size()) {
            auto& [size, offset, max_value] = info[block_id];
            Block data{};
            data_river.read(data, offset);
            int idx = std::lower_bound(data.begin(), data.begin() + size, node) - data.begin();
            while (idx < size && data[idx].same_key(node)) ret.push_back(data[idx++].value);
            if (idx != size)
                break;
            else
                block_id++;
        }
        return ret;
    }
};

int main() {
    std::cerr << "*" << std::endl;
    int Q;
    std::cin >> Q;
    BlockList BB("data_file", "info_file");
    while (Q--) {
        std::string op;
        std::cin >> op;
        string index;
        std::cin >> index;
        char key[65]{};
        strcpy(key, index.c_str());
        if (op == "insert") {
            int value;
            std::cin >> value;
            Node node;
            strcpy(node.key, key);
            node.value = value;
            BB.insert(node);
        }
        if (op == "delete") {
            int value;
            std::cin >> value;
            Node node;
            strcpy(node.key, key);
            node.value = value;
            BB.erase(node);
        }
        if (op == "find") {
            auto ans = BB.show(key);
            if (!ans.empty())
                for (auto i : ans) std::cout << i << " ";
            else
                std::cout << "null";
            std::cout << std::endl;
        }
    }
    return 0;
}
/*
sample1.in:
8
insert FlowersForAlgernon 1966
insert CppPrimer 2012
insert Dune 2021
insert CppPrimer 2001
find CppPrimer
find Java
delete Dune 2021
find Dune
*/