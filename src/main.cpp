#include <bits/stdc++.h>

#include "AccountManager.hpp"
#include "BookManager.hpp"
#include "Ledger.hpp"
#include "Parser.hpp"
#include "Validator.hpp"
#include "preclude.hpp"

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
    // add a ledger here。
    Ledger.push_operation(AccountManager.current_ID(), Type + " " + command, AccountManager.current_privilege(), Type == "buy" ? +money : -money);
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

bool run_command(bool gui_mode) {  // return false iff :: quit!
    if (!parser.read_line())
        return false;
    Type = parser.read_type();
    command = parser.read_command();
    if (gui_mode && Type == "__state__" && parser.endline()) {
        const int selected = AccountManager.current_select();
        std::cout << AccountManager.current_ID() << '\t' << AccountManager.current_privilege() << '\t';
        if (selected != -1)
            std::cout << BookManager.find_ISBN_by_offset(selected);
        std::cout << '\n';
        return true;
    }
    // Only the audit copy is changed. The parser still has the original arguments.
    if (gui_mode && (Type == "su" || Type == "passwd" || Type == "register" || Type == "useradd")) {
        auto end = command.find(' ');
        if (end != string::npos)
            command.replace(end, string::npos, " [redacted]");
    }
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
        auto id = AccountManager.current_ID();
        auto privilege = AccountManager.current_privilege();

        if (AccountManager.logout() == -1)
            return invalid();

        Ledger.push_operation(id, "logout", privilege, 0);
        return true;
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

int main(int argc, char** argv) {
    const bool gui_mode = argc == 2 && std::string(argv[1]) == "--gui";

    while (run_command(gui_mode)) {
        if (gui_mode)
            std::cout << "__END__" << std::endl;
    }

    return 0;
}