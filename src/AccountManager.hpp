#include <bits/stdc++.h>

#include "BlockList.hpp"
#include "MemoryRiver.hpp"

#pragma once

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