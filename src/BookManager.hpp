#pragma once

#include <bits/stdc++.h>

#include "BlockList.hpp"
#include "MemoryRiver.hpp"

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
long long to_num(const string& str) {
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
                    update.price = to_num(key);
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
            table += "[" + string(ISBN) + "]\t" + "[" + string(name) + "]\t" + string(author) + "\t[" + string(keyword) + "]\t[" + FEN(price) + "]\t[" + FEN(quantity) + "]\n";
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