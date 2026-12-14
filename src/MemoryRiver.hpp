#ifndef BPT_MEMORYRIVER_HPP
#define BPT_MEMORYRIVER_HPP

#include <bits/stdc++.h>

namespace MEMORYRIVER {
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
        assert(1 <= n && n <= info_len);

        file.seekg((n - 1) * sizeof(int));
        char* bytes = reinterpret_cast<char*>(&tmp);
        file.read(bytes, sizeof(int));
    }

    // 将tmp写入第n个int的位置，1_base
    void write_info(int tmp, int n) {
        assert(1 <= n && n <= info_len);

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
        assert(index >= 0);
        char* bytes = reinterpret_cast<char*>(&t);
        file.seekp(index);
        file.write(bytes, sizeofT);
        return;
    }
    void update(T* t, const int index, const int count) {
        assert(index >= 0 && count >= 0);
        char* bytes = reinterpret_cast<char*>(t);
        file.seekp(index);
        file.write(bytes, sizeofT * count);
        return;
    }

    // 读出位置索引index对应的T对象的值并赋值给t，保证调用的index都是由write函数产生
    void read(T& t, const int index) {
        assert(index >= 0);
        char* bytes = reinterpret_cast<char*>(&t);
        file.seekg(index);
        file.read(bytes, sizeofT);
        return;
    }
    void read(T* t, const int index, const int count) {
        assert(index >= 0 && count >= 0);
        char* bytes = reinterpret_cast<char*>(t);
        file.seekg(index);
        file.read(bytes, sizeofT * count);
        return;
    }

    // 删除位置索引index对应的对象(不涉及空间回收时，可忽略此函数)，保证调用的index都是由write函数产生
    void Delete(int index) {}  // TODO
};
};  // namespace MEMORYRIVER
using MEMORYRIVER::MemoryRiver;

#endif  // BPT_MEMORYRIVER_HPP
