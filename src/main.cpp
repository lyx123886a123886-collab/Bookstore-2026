#include <bits/stdc++.h>

#include "AccountManager.hpp"
#include "BookManager.hpp"
#include "Ledger.hpp"

#pragma once

using std::string;
using std::vector;

BOOKMANAGER::BookManager BookManager;
LEDGER::Ledger Ledger;
ACCOUNTMANAER::AccountManager AccountManager;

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
    long long input_FEN(const string& str) {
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
    string num_to_str(long long x) {
        string str;
        while (x) str.push_back('0' + x % 10), x /= 10;
        return str;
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
            string ISBN = string(it, str.end());
            if (ISBN == "" || !is_string(ISBN))
                return {"", ""};
            else
                return {type, ISBN};
        }
        if (type == "name" || type == "author" || type == "keyword") {
            if (str.end() - it < 3 || *(it + 1) != 34 || *(str.end() - 1) != 34)
                return {"", ""};
            string content = string(it + 2, str.end() - 1);
            if (!is_string(content))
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
            long long price = input_FEN(string(it, str.end()));
            if (!in(price, 1, 1e15))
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
Parser parser;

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
    Ledger.push_operation(AccountManager.current_ID(), command, AccountManager.current_privilege(), money);
    if (Type == "buy" || Type == "import") {
        Ledger.push_transaction(AccountManager.current_ID(), ISBN, Type, quantity, money);
    }
    return true;
}
inline bool in(const long long& var, const long long& range_lpos, const long long& range_rpos) { return var >= range_lpos && var <= range_rpos; }

/*
字符串长度问题：之后再check
*/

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
        if (!parser.endline())
            return invalid();
        if (new_password.empty())
            swap(current_password, new_password);
        if (current_password.empty() && AccountManager.current_privilege() != 7)
            return invalid();
        if (AccountManager.passwd(user_id, current_password, new_password) == -1)
            return invalid();
        else
            return valid();
    }

    if (Type == "useradd") {
        string user_id = parser.next(), password = parser.next();
        long long privilege = parser.to_num(parser.next());
        string user_name = parser.next();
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
        long long quantity = parser.to_num(parser.next());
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
        else
            return valid(ISBN, quantity, money);
    }

    if (Type == "import") {
        long long quantity = parser.to_num(parser.next());
        long long total_cost = parser.input_FEN(parser.next());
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
            long long Count = parser.to_num(parser.next());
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

    // most difficult : -modify
    if (Type == "show") {
        string index = parser.next();
        if (!parser.endline())
            return invalid();
        if (index.empty()) {
            std::cout << BookManager.show("", "");
            return valid();
        }

        auto [index_type, key] = parser.compile_index(index);
        if (index_type.empty() || index_type == "keyword" && find(key.begin(), key.end(), '|') != key.end())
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
        if (!parser.endline())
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