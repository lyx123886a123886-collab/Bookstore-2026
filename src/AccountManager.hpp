#include <bits/stdc++.h>

#include "BlockList.hpp"
#include "MemoryRiver.hpp"

#pragma once

using namespace std;

/*
和BookManager类似：
User信息：ID,username,password。这些东西存文件。
需要一个ID->offset的map。
还需要一个登录栈:为了避免过多访问user，看看登陆后user有什么是有用的：privilege
*/

struct User {
    char ID[31];
    char username[31];
    char password[31];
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

   public:
    AccountManager() : ID_map("ID_map"), user_river("Users") {}
    int su(const string& ID, const string& password) {}
    void
};