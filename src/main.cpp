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
inline bool invalid() { return std::cout << "Invalid\n", true; }

bool run_command() {  // return false iff :: quit!
    if (!parser.read_line())
        return false;
    auto Type = parser.read_type();
    if (Type == "")
        return true;  // empty line

    {  // check_least_privilege
        auto it = need_privilege.find(Type);
        if (it == need_privilege.end() || (*it).second > AccountManager.current_privilege())
            return invalid();
    }

    if (Type == "quit" || Type == "exit")
        return false;

    if (Type == "su") {
        string user_id = parser.next(), password = parser.next();
        if (user_id.empty() || !parser.is_string_strict(user_id) || !parser.is_string_strict(password) || !parser.next().empty())
            return invalid();
        if (AccountManager.su(user_id, password) == -1)
            return invalid();
        else
            return true;
    }

    if (Type == "logout") {
        if (!parser.next().empty())
            return invalid();
        if (AccountManager.logout() == -1)
            return invalid();
        else
            return true;
    }

    if (Type == "register") {
        string user_id, password;
    }
#undef invalid
}

int main() { return 0; }