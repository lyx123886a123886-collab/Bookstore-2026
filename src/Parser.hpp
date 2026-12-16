#pragma once
#include <bits/stdc++.h>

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