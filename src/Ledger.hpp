#pragma once
#include <bits/stdc++.h>

#include "MemoryRiver.hpp"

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
        if (count > total)
            return -1;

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