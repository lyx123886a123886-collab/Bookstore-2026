#include <bits/stdc++.h>

#include "MemoryRiver.hpp"

#pragma once

using namespace std;

struct Transaction {
    char user_id[31]{};
    char ISBN[21]{};

    bool is_buy;
    long long money;
    long long quantity;
    long long sum_income;
    long long sum_expense;
};

struct Operation {
    char user_id[31];
    int privilege;
};