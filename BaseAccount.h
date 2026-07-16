#ifndef BASEACCOUNT_H
#define BASEACCOUNT_H
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <ctime>
#include <direct.h>  // 添加用于创建目录

using namespace std;

struct TransactionRecord {
    string timeStr;
    string accNum;
    string type;
    double amount;
    double postBalance;
};

class BaseAccount {
protected:
    string accountNumber;
    string ownerName;
    double balance;
    int accountType;
    vector<TransactionRecord> history;

    // 辅助函数：实时保存单条日志
    void appendLogToFile(const TransactionRecord& log) {
        // 确保data目录存在
        _mkdir("data");

        ofstream outFile("data/logs.txt", ios::out | ios::app);
        if (!outFile) {
            outFile.open("data/logs.txt", ios::out | ios::app);
            if (!outFile) return;
        }
        outFile << log.accNum << "|" << log.timeStr << "|"
            << log.type << "|" << log.amount << "|" << log.postBalance << endl;
        outFile.close();
    }

public:
    BaseAccount(string acc, string name, double bal, int type)
        : accountNumber(acc), ownerName(name), balance(bal), accountType(type) {}

    virtual ~BaseAccount() {}

    string getAccountNumber() const { return accountNumber; }
    string getOwnerName() const { return ownerName; }
    double getBalance() const { return balance; }
    const vector<TransactionRecord>& getHistory() const { return history; }

    // 供 StorageManager 加载历史日志使用
    void addHistoryDirectly(const TransactionRecord& tr) {
        history.push_back(tr);
    }

    // 清空历史记录（用于加载时避免重复）
    void clearHistory() {
        history.clear();
    }

    string getCurrentTime() {
        time_t now = time(0);
        struct tm ltm;
#ifdef _WIN32
        localtime_s(&ltm, &now);
#else
        localtime_r(&now, &ltm);
#endif
        char buf[80];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &ltm);
        return string(buf);
    }

    void recordTransaction(string type, double amt) {
        TransactionRecord tr;
        tr.timeStr = getCurrentTime();
        tr.accNum = accountNumber;
        tr.type = type;
        tr.amount = amt;
        tr.postBalance = balance;
        history.push_back(tr);

        // 实时保存日志到文件
        appendLogToFile(tr);
    }

    virtual void deposit(double amount) {
        if (amount > 0) {
            balance += amount;
            recordTransaction("存款", amount);
        }
    }

    virtual bool executeTransaction(double amount) = 0;
    virtual void display() const = 0;
    virtual void settleInterest() = 0;
    int getAccountType() const { return accountType; }

    friend ostream& operator<<(ostream& os, const BaseAccount& acc) {
        os << acc.accountNumber << " " << acc.ownerName << " " << acc.balance << " " << acc.accountType;
        return os;
    }
};

#endif