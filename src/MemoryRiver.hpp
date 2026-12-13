/*
我的想法是：
双文件
一个文件存数据
一个文件存索引
所以river需要魔改一下，需要支持批量写入和批量写出
*/
#ifndef BPT_MEMORYRIVER_HPP
#define BPT_MEMORYRIVER_HPP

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

    MemoryRiver(const string& file_name) : file_name(file_name) {}

    void initialise(string FN = "") {
        if (FN != "")
            file_name = FN;
        file.open(file_name, std::ios::out | std::ios::binary);
        int tmp = 0;
        for (int i = 0; i < info_len; ++i) file.write(reinterpret_cast<char*>(&tmp), sizeof(int));
        file.close();
    }

    // 读出第n个int的值赋给tmp，1_base
    void get_info(int& tmp, int n) {
        if (n > info_len)
            return;

        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);

        file.seekg((n - 1) * sizeof(int));
        char* bytes = reinterpret_cast<char*>(&tmp);
        file.read(bytes, sizeof(int));

        file.close();
    }

    // 将tmp写入第n个int的位置，1_base
    void write_info(int tmp, int n) {
        if (n > info_len)
            return;

        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);

        file.seekp((n - 1) * sizeof(int));
        char* bytes = reinterpret_cast<char*>(&tmp);
        file.write(bytes, sizeof(int));

        file.close();
    }

    // 在文件合适位置写入类对象t，并返回写入的位置索引index
    // 位置索引意味着当输入正确的位置索引index，在以下三个函数中都能顺利的找到目标对象进行操作
    // 位置索引index可以取为对象写入的起始位置
    int write(T& t) {
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        char* bytes = reinterpret_cast<char*>(&t);
        file.seekp(0, std::ios::end);
        int ret = file.tellp();
        file.write(bytes, sizeofT);
        file.close();
        return ret;
    }

    // 用t的值更新位置索引index对应的对象，保证调用的index都是由write函数产生
    void update(T& t, const int index) {
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        char* bytes = reinterpret_cast<char*>(&t);
        file.seekp(index);
        file.write(bytes, sizeofT);
        file.close();
        return;
    }
    void update_int(int& t, const int index, const int offset) {
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        char* bytes = reinterpret_case<char*>(&t);
        file.seekp(index + offset);
        file.write(bytes, sizeof(int));
        file.close();
        return;
    }

    // 读出位置索引index对应的T对象的值并赋值给t，保证调用的index都是由write函数产生
    void read(T& t, const int index) {
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        char* bytes = reinterpret_cast<char*>(&t);
        file.seekg(index);
        file.read(bytes, sizeofT);
        file.close();
        return;
    }
    void read_int(int& t, const int index, const int offset) {
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        char* bytes = reinterpret_case<char*>(&t);
        file.seekg(index + offset);
        file.read(bytes, sizeof(int));
        file.close();
        return;
    }

    // 删除位置索引index对应的对象(不涉及空间回收时，可忽略此函数)，保证调用的index都是由write函数产生
    void Delete(int index) {}
};

#endif  // BPT_MEMORYRIVER_HPP
