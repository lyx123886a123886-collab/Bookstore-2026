#include <bits/stdc++.h>

// MemoryRiver.hpp
#ifndef BPT_MEMORYRIVER_HPP
#define BPT_MEMORYRIVER_HPP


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

// BlockList.hpp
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
    MemoryRiver<Block, 0> data_river;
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
        copy(data_L.begin(), data_L.begin() + info_L.size, data.begin());
        copy(data_R.begin(), data_R.begin() + info_R.size, data.begin() + info_L.size);
        Blockinfo new_info{info_L.size + info_R.size, info_L.offset, data[info_L.size + info_R.size - 1]};

        data_river.update(data, new_info.offset);
        data_river.Delete(info_L.offset ^ info_R.offset ^ new_info.offset);

        info[block_id] = new_info;
        info.erase(info.begin() + block_id + 1);
        return true;
    }

   public:
    explicit BlockList(const string& file_name) : data_river("data_" + file_name), info_river("info_" + file_name) {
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
            info.push_back({1, data_river.write(data), node});
            return;
        }
        int block_id = lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();
        if (block_id == info.size())
            block_id--;

        auto& [size, offset, max_value] = info[block_id];

        Block data{};
        data_river.read(data, offset);
        int pos = lower_bound(data.begin(), data.begin() + size, node) - data.begin();  //[0,pos-1]: keep stationary //[pos,size-1]: -> [pos+1,size]
        if (pos < size && data[pos] == node)
            return;
        move_backward(data.begin() + pos, data.begin() + size, data.begin() + size + 1);
        data[pos] = node;

        max_value = data[size];
        size++;

        if (!split(block_id, data))
            data_river.update(data, offset);
    }
    int erase(const string& key, const int& value) {  // return -1:means unfound //  return 0:means found
        Node node(key, value);
        int block_id = lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();
        if (block_id == info.size())
            return -1;

        auto& [size, offset, max_value] = info[block_id];

        Block data{};
        data_river.read(data, offset);
        int pos = lower_bound(data.begin(), data.begin() + size, node) - data.begin();  //[0,pos-1]: keep stationary //[pos,size-1]: -> [pos+1,size]
        if (!(pos < size && data[pos] == node))
            return -1;
        move(data.begin() + pos + 1, data.begin() + size, data.begin() + pos);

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
    vector<int> find(const string& key) {
        Node node(key, -1);
        int block_id = lower_bound(info.begin(), info.end(), node, [](const Blockinfo& block, const Node& node) -> bool { return block.max_value < node; }) - info.begin();

        vector<int> ret{};

        while (block_id < info.size()) {
            auto& [size, offset, max_value] = info[block_id];
            Block data{};
            data_river.read(data, offset);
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
            data_river.read(data, offset);
            for (int idx = 0; idx < size; ++idx) ret.push_back(data[idx].value);
        }
        return ret;
    }
};
}  // namespace BLOCKLIST
using BLOCKLIST::BlockList;

// AccountManager.hpp
namespace ACCOUNTMANAER {
using namespace std;

/*
和BookManager类似：
User信息：ID,username,password。这些东西存文件。
需要一个ID->offset的map。
还需要一个登录栈:为了避免过多访问user，看看登陆后user有什么是有用的：privilege
*/

struct User {
    char ID[31]{};
    char username[31]{};
    char password[31]{};
    int privilege;
};

struct Session {
    int user_offset;
    int select = -1;
    int privilege;
};

class AccountManager {
   private:
    vector<Session> sessions;
    map<int, int> login_count;
    MemoryRiver<User, 0> user_river;
    BlockList<30> ID_map;
    int find_offset_by_ID(const string& ID) {
        auto offsets = ID_map.find(ID);
        assert(offsets.size() <= 1);
        if (offsets.empty())
            return -1;
        else
            return offsets[0];
    }
    int create_user(const string& ID, const string& password, const int& privilege, const string& username) {  // return the offset//must be valid
        User user;
        strcpy(user.ID, ID.c_str());
        strcpy(user.password, password.c_str());
        strcpy(user.username, username.c_str());
        user.privilege = privilege;
        int offset = user_river.write(user);
        ID_map.insert(ID, offset);
        return offset;
    }

   public:
    AccountManager() : user_river("Users"), ID_map("ID_map") {
        if (find_offset_by_ID("root") == -1)
            create_user("root", "sjtu", 7, "lyx123886a123886");
    }
    int current_privilege() const { return sessions.empty() ? 0 : sessions.back().privilege; }
    int current_select() const { return sessions.empty() ? -1 : sessions.back().select; }
    string current_ID() {
        if (sessions.empty())
            return "";
        User user;
        user_river.read(user, sessions.back().user_offset);
        return user.ID;
    }
    void set_select(const int& select) {
        assert(!sessions.empty());
        sessions.back().select = select;
    }

    int su(const string& ID, const string& password) {
        int offset = find_offset_by_ID(ID);
        if (offset == -1)
            return -1;
        User user;
        user_river.read(user, offset);
        if (password.empty() && current_privilege() <= user.privilege || !password.empty() && strcmp(user.password, password.c_str()) != 0)
            return -1;  // not match!

        login_count[offset]++;
        sessions.push_back({offset, -1, user.privilege});
        return 0;
    }
    int reg(const string& ID, const string& password, const string& username) {
        if (find_offset_by_ID(ID) != -1)
            return -1;
        create_user(ID, password, 1, username);
        return 0;
    }
    int del(const string& ID) {
        int offset = find_offset_by_ID(ID);
        if (offset == -1)
            return -1;
        if (login_count.find(offset) != login_count.end())
            return -1;
        ID_map.erase(ID, offset);
        return 0;
    }
    int logout() {
        if (sessions.empty())
            return -1;
        int offset = sessions.back().user_offset;
        {
            auto it = login_count.find(offset);
            if (!--(*it).second)
                login_count.erase(it);
        }
        sessions.pop_back();
        return 0;
    }
    int passwd(const string& ID, const string& current_password, const string& new_password) {
        int offset = find_offset_by_ID(ID);
        if (offset == -1)
            return -1;
        User user;
        user_river.read(user, offset);
        if (current_password.empty() && current_privilege() < 7 || !current_password.empty() && strcmp(user.password, current_password.c_str()) != 0)
            return -1;
        strcpy(user.password, new_password.c_str());
        user_river.update(user, offset);
        return 0;
    }
    int useradd(const string& ID, const string& password, const int& privilege, const string& username) {
        if (find_offset_by_ID(ID) != -1 || privilege >= current_privilege())
            return -1;
        create_user(ID, password, privilege, username);
        return 0;
    }
};
};  // namespace ACCOUNTMANAER
// using ACCOUNTMANAER::AccountManager;

// preclude.hpp
std::string output_by_FEN(long long number, const int& see_flag = 0) {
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
long long str_to_num(const std::string& str) {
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
long long input_FEN(const std::string& str) {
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
std::string num_to_str(long long x) {
    if (!x)
        return "0";
    std::string str;
    while (x) str.push_back('0' + x % 10), x /= 10;
    reverse(str.begin(), str.end());
    return str;
}

// BookManager.hpp
/*
Book:单独存储
四个map
*/

namespace BOOKMANAGER {
using namespace std;

struct Book {
    char ISBN[21]{};
    char name[61]{};
    char author[61]{};
    char keyword[61]{};
    long long price = 0;
    long long quantity = 0;
};

struct BookChange {
    string ISBN;
    string name;
    string author;
    string keyword;
    long long price = -1;
};

/*
Parser时：
把modify保存为Change形式，""和-1代表不更改
把show保存为(type,key)形式
*/

class BookManager {
   private:
    MemoryRiver<Book, 0> book_river;
    BlockList<20> ISBN_map;
    BlockList<60> name_map;
    BlockList<60> author_map;
    BlockList<60> keyword_map;
    int find_offset_by_ISBN(const string& ISBN) {
        auto ret = ISBN_map.find(ISBN);
        assert(ret.size() <= 1);
        return ret.empty() ? -1 : ret[0];
    }
    vector<string> dump(string str) {
        if (str.empty())
            return {};
        str.push_back('|');
        vector<string> ret;
        for (auto beg = str.begin(), div = find(beg, str.end(), '|'); div != str.end(); beg = next(div), div = find(beg, str.end(), '|')) ret.push_back(string(beg, div));
        return ret;
    }

   public:
    BookManager() : ISBN_map("ISBN_map"), name_map("name_map"), author_map("author_map"), keyword_map("keyword_map"), book_river("Books") {}
    string find_ISBN_by_offset(const int& offset) {
        Book book;
        book_river.read(book, offset);
        return book.ISBN;
    }
    int select(const string& ISBN) {
        int offset = find_offset_by_ISBN(ISBN);
        if (offset != -1)
            return offset;  // found
        Book new_book;
        strcpy(new_book.ISBN, ISBN.c_str());
        offset = book_river.write(new_book);

        ISBN_map.insert(ISBN, offset);
        return offset;
    }
    long long buy(const string& ISBN, const long long& Quantity) {
        int offset = find_offset_by_ISBN(ISBN);
        if (offset == -1 || Quantity <= 0)
            return -1;  //"Invalid"
        Book book;
        book_river.read(book, offset);
        if (book.quantity < Quantity)
            return -1;
        book.quantity -= Quantity;
        book_river.update(book, offset);

        long long cost = Quantity * book.price;
        return cost;
    }
    int import(const int& offset, const long long& Quantity) {
        if (offset == -1 || Quantity <= 0)
            return -1;
        Book book;
        book_river.read(book, offset);
        book.quantity += Quantity;
        book_river.update(book, offset);
        return 0;
    }
    int modify(const int& offset, const vector<pair<string, string>>& upds) {
        BookChange update;
        {
            for (auto [type, key] : upds) {
                if (type == "ISBN")
                    update.ISBN = key;
                if (type == "name")
                    update.name = key;
                if (type == "author")
                    update.author = key;
                if (type == "keyword") {
                    update.keyword = key;
                }
                if (type == "price") {
                    update.price = str_to_num(key);
                    if (update.price == -1)
                        return -1;  // means invalid!
                }
            }
        }
        if (offset == -1)
            return -1;
        auto& [ISBN, name, author, keyword, price] = update;
        if (!ISBN.empty() && !ISBN_map.find(ISBN).empty())
            return -1;
        Book book;
        book_river.read(book, offset);
        if (ISBN != "") {
            string old_ISBN = book.ISBN;
            if (!old_ISBN.empty())
                ISBN_map.erase(old_ISBN, offset);
            strcpy(book.ISBN, ISBN.c_str());
            ISBN_map.insert(ISBN, offset);
        }
        if (name != "") {
            string old_name = book.name;
            if (!old_name.empty())
                name_map.erase(old_name, offset);
            strcpy(book.name, name.c_str());
            name_map.insert(name, offset);
        }
        if (author != "") {
            string old_author = book.author;
            if (!old_author.empty())
                author_map.erase(old_author, offset);
            strcpy(book.author, author.c_str());
            author_map.insert(author, offset);
        }
        if (keyword != "") {
            string old_keyword = book.keyword;
            auto old_keywords = dump(old_keyword);
            for (auto key : old_keywords) {
                int valid = keyword_map.erase(key, offset);
                assert(valid != -1);
            }
            strcpy(book.keyword, keyword.c_str());
            auto keywords = dump(keyword);
            for (auto key : keywords) keyword_map.insert(key, offset);
        }
        if (price != -1) {
            book.price = price;
        }
        book_river.update(book, offset);
        return 0;
    }
    string make_table(const vector<Book>& books) {
        string table;
        for (auto [ISBN, name, author, keyword, price, quantity] : books)
            table += string(ISBN) + "\t" + string(name) + "\t" + string(author) + "\t" + string(keyword) + "\t" + output_by_FEN(price) + "\t" + num_to_str(quantity) + "\n";
        if (table.empty())
            table += "\n";
        return table;
    }
    string show(const string& type, const string& key) {
        vector<int> offsets;
        if (type == "")
            offsets = ISBN_map.show_all();
        if (type == "ISBN")
            offsets = ISBN_map.find(key);
        if (type == "name")
            offsets = name_map.find(key);
        if (type == "author")
            offsets = author_map.find(key);
        if (type == "keyword")
            offsets = keyword_map.find(key);
        vector<Book> books;
        for (auto offset : offsets) {
            Book book;
            book_river.read(book, offset);
            books.push_back(book);
        }
        sort(books.begin(), books.end(), [](const Book& book1, const Book& book2) { return strcmp(book1.ISBN, book2.ISBN) < 0; });
        return make_table(books);
    }
};
};  // namespace BOOKMANAGER

// using BOOKMANAGER::Book;
// using BOOKMANAGER::BookChange;
// using BOOKMANAGER::BookManager;

// Ledger.hpp
namespace LEDGER {
using namespace std;

struct Transaction {
    char user_id[31]{};
    char ISBN[21]{};

    bool is_buy;
    long long quantity;
    long long money;
    long long sum_income = 0;
    long long sum_expense = 0;
};

struct Operation {
    char user_id[31]{};
    char command[300]{};
    int privilege;
    long long finance;  //
};

string FEN(long long number, const int& see_flag = 0) {
    string str, flag = (number > 0) ? "+" : "-";
    number = abs(number);
    while (number) str.push_back('0' + number % 10), number /= 10;
    while (str.length() < 3) str.push_back('0');

    if (see_flag)
        str += flag;

    reverse(str.begin(), str.end());
    string ret(str.begin(), str.end() - 2);
    ret.push_back('.');
    ret += string(str.end() - 2, str.end());
    return ret;
}

class Ledger {
   private:
    MemoryRiver<Transaction, 1> transaction_river;
    MemoryRiver<Operation, 1> operation_river;

   public:
    Ledger() : transaction_river("finance"), operation_river("log") {}
    void push_transaction(const string& user_id, const string& ISBN, const string& Type, const long long& quantity, const long long& money) {
        int total;
        transaction_river.get_info(total, 1);
        total++;
        Transaction transaction;

        strcpy(transaction.user_id, user_id.c_str());
        strcpy(transaction.ISBN, ISBN.c_str());
        transaction.is_buy = (Type == "buy");
        assert(Type == "buy" || Type == "import");
        transaction.quantity = quantity;
        transaction.money = money;
        if (transaction.is_buy)
            transaction.sum_income += money;
        else
            transaction.sum_expense += money;

        if (total > 1) {
            Transaction last_one;
            transaction_river.read(last_one, transaction_river.begin() + sizeof(Transaction) * (total - 1 - 1));
            transaction.sum_income += last_one.sum_income;
            transaction.sum_expense += last_one.sum_expense;
        }

        transaction_river.write_info(total, 1);
        transaction_river.write(transaction);
    }
    void push_operation(const string& user_id, const string& command, const int& privilege, const long long& finance) {
        int total;
        operation_river.get_info(total, 1);
        total++;
        Operation operation;
        strcpy(operation.user_id, user_id.c_str());
        strcpy(operation.command, command.c_str());
        operation.privilege = privilege;
        operation.finance = finance;
        operation_river.write(operation);      //!
        operation_river.write_info(total, 1);  //!
    }
    int show_finance(long long count) {
        long long income = 0;
        long long expense = 0;
        int total;
        transaction_river.get_info(total, 1);
        if (count == 0) {
            // std::cout << "+ 0.00 - 0.00\n";
            std::cout << "\n";
            return 0;
        }
        if (total == 0) {
            std::cout << "+ 0.00 - 0.00\n";
            return 0;
        }
        if (count == -1)
            count = total;
        if (count > total)
            return -1;

        income = expense = 0;
        if (total) {
            Transaction transaction;
            transaction_river.read(transaction, transaction_river.begin() + sizeof(Transaction) * (total - 1));
            income += transaction.sum_income;
            expense += transaction.sum_expense;
        }
        if (total - count) {
            Transaction transaction;
            transaction_river.read(transaction, transaction_river.begin() + sizeof(Transaction) * (total - count - 1));
            income -= transaction.sum_income;
            expense -= transaction.sum_expense;
        }

        std::cout << "+ " << FEN(income) << " - " << FEN(expense) << "\n";
        return 0;
    }
    void report_finance() {
        int total;
        transaction_river.get_info(total, 1);
        vector<Transaction> transactions(total);
        transaction_river.read(transactions.data(), transaction_river.begin(), total);
        for (int idx = 1; idx <= total; ++idx) {
            Transaction transaction = transactions[idx - 1];
            // Transaction transaction;
            // transaction_river.read(transaction, transaction_river.begin() + sizeof(Transaction) * (idx - 1));
            cout << "[" << idx << "] ";
            cout << "operator:: " << transaction.user_id << " | ";
            cout << "Type:: " << (transaction.is_buy ? "buy" : "import") << " | ";
            cout << "ISBN:: " << transaction.ISBN << " | ";
            cout << "quantity:: " << transaction.quantity << " | ";
            cout << "income:: " << FEN(transaction.is_buy ? transaction.money : 0) << " | ";
            cout << "expense:: " << FEN(transaction.is_buy ? 0 : transaction.money) << " |\n";
        }
        return;
    }
    void log() {
        int total;
        operation_river.get_info(total, 1);
        vector<Operation> operations(total);
        operation_river.read(operations.data(), operation_river.begin(), total);
        for (int idx = 1; idx <= total; ++idx) {
            // Operation operation;
            // operation_river.read(operation, operation_river.begin() + sizeof(Operation) * (idx - 1));
            Operation operation = operations[idx - 1];
            cout << "[" << operation.user_id << "] ";
            cout << operation.command;
            if (operation.finance)
                cout << "   " << FEN(operation.finance, 1);
            cout << "\n";
        }
        return;
    }
    void report_employee() {
        map<string, vector<string>> user_id_map;
        int total;
        operation_river.get_info(total, 1);
        vector<Operation> operations(total);
        operation_river.read(operations.data(), operation_river.begin(), total);
        for (int idx = 1; idx <= total; ++idx) {
            // Operation operation;
            // operation_river.read(operation, operation_river.begin() + sizeof(Operation) * (idx - 1));
            Operation operation = operations[idx - 1];
            if (operation.privilege != 3)
                continue;  // notice ,only collect employee!
            string line;
            line += string(operation.command);
            if (operation.finance)
                line += "   " + FEN(operation.finance, 1);
            user_id_map[string(operation.user_id)].push_back(line);
        }
        for (auto [user_id, lines] : user_id_map) {
            // cout<< user_id <<"::\n"
            cout << "Employee: " << user_id << "\n";
            for (auto line : lines) cout << "   " << line << "\n";
        }
        return;
    }
};
};  // namespace LEDGER
// using LEDGER::Ledger;

// Parser.hpp
namespace PARSER {
using namespace std;
inline bool in(const long long& var, const long long& range_lpos, const long long& range_rpos) { return var >= range_lpos && var <= range_rpos; }

class Parser {
   private:
    vector<string> sentences;
    int cur;

   public:
    bool read_line() {
        sentences.clear();
        cur = 0;
        string line;
        if (!std::getline(std::cin, line))
            return false;
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();  // notice here!
        int len = line.length();
        for (int l = 0, r; l < len; l = r + 1) {
            r = l;
            if (line[l] == ' ')
                continue;  //!!
            while (r + 1 < len && line[r + 1] != ' ') r++;
            sentences.push_back(string(line.begin() + l, line.begin() + r + 1));
        }
        return true;
    }  // read a line,divided it into substring (divided only by ' ')
    string next() {
        if (cur == sentences.size())
            return "";  // nothing!
        else
            return sentences[cur++];
    }
    bool endline() { return cur == sentences.size(); }
    string read_type() {
        assert(cur == 0);
        if (sentences.size() >= 2) {
            string type2 = sentences[0] + " " + sentences[1];
            if (type2 == "report employee" || type2 == "report finance" || type2 == "show finance") {
                next(), next();
                return type2;
            }
        }
        return next();
    }
    string read_command() {
        string command;
        for (int idx = cur; idx < sentences.size(); ++idx) {
            if (!command.empty())
                command += " ";
            command += sentences[idx];
        }
        return command;
    }
    std::pair<string, string> compile_index(string str) {
        // return {"",""} when invalid
        if (str[0] != '-')
            return {"", ""};
        auto it = find(str.begin(), str.end(), '=');
        if (it == str.end())
            return {"", ""};

        string type = string(str.begin() + 1, it);

        if (type == "ISBN") {
            string ISBN = string(it + 1, str.end());
            if (ISBN == "" || !is_string(ISBN))
                return {"", ""};
            else
                return {type, ISBN};
        }
        if (type == "name" || type == "author" || type == "keyword") {
            if (str.end() - it < 4 || *(it + 1) != 34 || *(str.end() - 1) != 34)
                return {"", ""};
            string content = string(it + 2, str.end() - 1);
            if (!is_string(content) || find(content.begin(), content.end(), '"') != content.end())
                return {"", ""};
            else if (type != "keyword")
                return {type, content};
            else {  // check: non-empty/unique/is_string
                // type == keyword
                vector<string> different_keyword;
                auto st = content.begin();
                while (1) {
                    auto div = find(st, content.end(), '|');
                    string a_keyword = string(st, div);
                    if (a_keyword.empty())
                        return {"", ""};
                    different_keyword.push_back(a_keyword);
                    if (div == content.end())
                        break;
                    st = div + 1;
                }
                sort(different_keyword.begin(), different_keyword.end());
                if (unique(different_keyword.begin(), different_keyword.end()) != different_keyword.end())
                    return {"", ""};
                else
                    return {type, content};
            }
        }
        if (type == "price") {
            long long price = input_FEN(string(it + 1, str.end()));
            if (!in(price, /*1*/ 0, 1e15))
                return {"", ""};
            else
                return {type, num_to_str(price)};
        }

        return {"", ""};  // invalid case!
    }
    bool is_string_strict(const string& str) {
        for (const char& ch : str) {
            bool flag = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || (ch == '_');
            if (!flag)
                return false;
        }
        return true;
    }
    bool is_string(const string& str) {
        for (const char& ch : str) {
            bool flag = (ch >= 33 && ch <= 126);
            if (!flag)
                return false;
        }
        return true;
    }
};
};  // namespace PARSER

// main.cpp
using std::string;
using std::vector;

BOOKMANAGER::BookManager BookManager;
LEDGER::Ledger Ledger;
ACCOUNTMANAER::AccountManager AccountManager;
PARSER::Parser parser;

/*
return:
0:empty line
-1:invalid
1:simple line
2:must break !
*/
/*
Parser只是封装了一些需要用到的函数，实际上要一边写run_command一边写Parser
*/

std::map<string, int> need_privilege{
    {"quit", 0},         {"exit", 0},

    {"su", 0},           {"logout", 1}, {"register", 0},       {"passwd", 1},          {"useradd", 3}, {"delete", 7},

    {"show", 1},         {"buy", 1},    {"select", 3},         {"modify", 3},          {"import", 3},

    {"show finance", 7}, {"log", 7},    {"report finance", 7}, {"report employee", 7},
};

string Type, command;  // here
inline bool invalid() { return std::cout << "Invalid\n", true; }
inline bool valid(string ISBN = "", long long quantity = 0, long long money = 0) {
    // add a ledger here
    Ledger.push_operation(AccountManager.current_ID(), Type + " " + command, AccountManager.current_privilege(), money);
    if (Type == "buy" || Type == "import") {
        Ledger.push_transaction(AccountManager.current_ID(), ISBN, Type, quantity, money);
    }
    return true;
}
inline bool in(const long long& var, const long long& range_lpos, const long long& range_rpos) { return var >= range_lpos && var <= range_rpos; }

bool valid_index_length(const string& index) {
    auto pos = index.find('=');
    if (pos == string::npos)
        return false;
    string option = index.substr(0, pos);
    auto len = index.length() - pos - 1;
    if (option == "-ISBN")
        return len <= 20;
    if (option == "-price")
        return len <= 13;
    // name、author、keyword 的长度不含两端的双引号，格式由 compile_index 检查。
    return len <= 60 + 2;
}

/*
keyword合法性判断还是放进Parser里面吧。
另外，main要判断一下show的时候keyword只能有一个 //solved
*/

bool run_command() {  // return false iff :: quit!
    if (!parser.read_line())
        return false;
    Type = parser.read_type();
    command = parser.read_command();
    if (Type == "")
        return true;  // empty line

    {  // check_least_privilege
        auto it = need_privilege.find(Type);
        if (it == need_privilege.end() || (*it).second > AccountManager.current_privilege())
            return invalid();
    }

    if (Type == "quit" || Type == "exit") {
        if (!parser.endline())
            return invalid();
        else
            return false;
    }

    if (Type == "su") {
        string user_id = parser.next(), password = parser.next();
        if (user_id.length() > 30 || password.length() > 30)
            return invalid();
        if (!parser.endline())
            return invalid();
        if (user_id.empty() || !parser.is_string_strict(user_id) || !parser.is_string_strict(password))
            return invalid();
        if (AccountManager.su(user_id, password) == -1)
            return invalid();
        else
            return valid();
    }

    if (Type == "logout") {
        if (!parser.endline())
            return invalid();
        if (AccountManager.logout() == -1)
            return invalid();
        else
            return valid();
    }

    if (Type == "register") {
        string user_id, password, user_name;
        user_id = parser.next();
        password = parser.next();
        user_name = parser.next();
        if (user_id.length() > 30 || password.length() > 30 || user_name.length() > 30)
            return invalid();
        if (!parser.endline())
            return invalid();
        bool ok = true;
        ok &= !user_id.empty() && parser.is_string_strict(user_id);
        ok &= !password.empty() && parser.is_string_strict(password);
        ok &= !user_name.empty() && parser.is_string(user_name);
        if (!ok || AccountManager.reg(user_id, password, user_name) == -1)
            return invalid();
        else
            return valid();
    }

    if (Type == "passwd") {
        string user_id = parser.next(), current_password = parser.next(), new_password = parser.next();
        if (user_id.length() > 30 || current_password.length() > 30 || new_password.length() > 30)
            return invalid();
        if (!parser.endline())
            return invalid();
        if (new_password.empty())
            swap(current_password, new_password);
        if (current_password.empty() && AccountManager.current_privilege() != 7)
            return invalid();
        if (!parser.is_string_strict(new_password) || new_password.empty())
            return invalid();
        if (AccountManager.passwd(user_id, current_password, new_password) == -1)
            return invalid();
        else
            return valid();
    }

    if (Type == "useradd") {
        string user_id = parser.next(), password = parser.next();
        string privilege_str = parser.next();
        if (privilege_str.length() != 1)
            return invalid();
        long long privilege = str_to_num(privilege_str);
        string user_name = parser.next();
        if (user_id.length() > 30 || password.length() > 30 || user_name.length() > 30)
            return invalid();
        if (!parser.endline())
            return invalid();
        bool ok = true;
        ok &= !user_id.empty() && parser.is_string_strict(user_id);
        ok &= !password.empty() && parser.is_string_strict(password);
        ok &= !user_name.empty() && parser.is_string(user_name);
        if (!ok)
            return invalid();
        if (privilege != 1 && privilege != 3 && privilege != 7)
            return invalid();
        if (!(privilege < AccountManager.current_privilege()))
            return invalid();
        if (AccountManager.useradd(user_id, password, privilege, user_name) == -1)
            return invalid();
        else
            return valid();
    }

    if (Type == "delete") {
        string user_id = parser.next();
        if (user_id.length() > 30)
            return invalid();
        if (!parser.endline())
            return invalid();
        bool ok = true;
        ok &= !user_id.empty() && parser.is_string_strict(user_id);
        if (!ok)
            return invalid();
        if (AccountManager.del(user_id) == -1)
            return invalid();
        else
            return valid();
    }

    if (Type == "buy") {
        string ISBN = parser.next();
        string quantity_str = parser.next();
        if (ISBN.length() > 20 || quantity_str.length() > 10)
            return invalid();
        long long quantity = str_to_num(quantity_str);
        if (!parser.endline())
            return invalid();
        bool ok = true;
        ok &= !ISBN.empty() && parser.is_string(ISBN);
        if (!ok)
            return invalid();
        if (!in(quantity, 1, 2147483647))
            return invalid();
        long long money = BookManager.buy(ISBN, quantity);

        if (money == -1)
            return invalid();
        else {
            std::cout << output_by_FEN(money) << "\n";
            return valid(ISBN, quantity, money);
        }
    }

    if (Type == "import") {
        string quantity_str = parser.next(), cost_str = parser.next();
        if (quantity_str.length() > 10 || cost_str.length() > 13)
            return invalid();
        long long quantity = str_to_num(quantity_str);
        long long total_cost = input_FEN(cost_str);
        long long money = total_cost;
        if (!parser.endline())
            return invalid();
        if (!in(quantity, 1, 2147483647) || !in(total_cost, 1, 1e16) || BookManager.import(AccountManager.current_select(), quantity) == -1)
            return invalid();
        else
            return valid(BookManager.find_ISBN_by_offset(AccountManager.current_select()), quantity, money);
    }

    if (Type == "show finance") {
        if (parser.endline()) {
            Ledger.show_finance(-1);
            return valid();
        } else {
            string count_str = parser.next();
            if (count_str.length() > 10)
                return invalid();
            long long Count = str_to_num(count_str);
            if (!parser.endline() || !in(Count, 0, 2147483647))
                return invalid();
            if (Ledger.show_finance(Count) == -1)
                return invalid();
            else
                return valid();
        }
    }

    if (Type == "report finance") {
        if (!parser.endline())
            return invalid();
        Ledger.report_finance();
        return valid();
    }

    if (Type == "report employee") {
        if (!parser.endline())
            return invalid();
        Ledger.report_employee();
        return valid();
    }

    if (Type == "log") {
        if (!parser.endline())
            return invalid();
        Ledger.log();
        return valid();
    }

    if (Type == "show") {
        string index = parser.next();
        if (!parser.endline())
            return invalid();
        if (index.empty()) {
            std::cout << BookManager.show("", "");
            return valid();
        }

        if (!valid_index_length(index))
            return invalid();
        auto [index_type, key] = parser.compile_index(index);
        if (index_type.empty() || index_type == "keyword" && find(key.begin(), key.end(), '|') != key.end() || index_type == "price")
            return invalid();  //!
        std::cout << BookManager.show(index_type, key);
        return valid();
    }

    if (Type == "modify") {
        if (parser.endline())
            return invalid();
        // at least one!!
        string index;
        vector<std::pair<string, string>> compiled;
        vector<string> check_multi;
        while (!parser.endline()) {
            index = parser.next();
            if (!valid_index_length(index))
                return invalid();
            auto [index_type, key] = parser.compile_index(index);
            if (index_type.empty())
                return invalid();
            compiled.push_back({index_type, key});
            check_multi.push_back(index_type);
        }

        sort(check_multi.begin(), check_multi.end());
        if (unique(check_multi.begin(), check_multi.end()) != check_multi.end())
            return invalid();
        if (BookManager.modify(AccountManager.current_select(), compiled) == -1)
            return invalid();
        else
            return valid();
    }
    if (Type == "select") {
        string ISBN = parser.next();
        if (ISBN.length() > 20 || !parser.endline())
            return invalid();
        bool ok = true;
        ok &= !ISBN.empty() && parser.is_string(ISBN);
        if (!ok)
            return invalid();
        int offset = BookManager.select(ISBN);
        assert(offset != -1);
        AccountManager.set_select(offset);
        return valid();
    }

    assert(0);
    return 114514;
}

int main() {
    while (run_command());
    return 0;
}
