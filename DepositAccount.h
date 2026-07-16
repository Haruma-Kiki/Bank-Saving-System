#ifndef DEPOSITACCOUNT_H
#define DEPOSITACCOUNT_H

#include "BaseAccount.h"
#include <iostream>
#include <iomanip>


// 第二层：储蓄账户抽象类 (DepositAccount)

class DepositAccount : public BaseAccount {
public:
    DepositAccount(string acc, string name, double bal, int type)
        : BaseAccount(acc, name, bal, type) {}

    // 实现了取款/交易逻辑：储蓄账户余额不能为负
    bool executeTransaction(double amount) override {
        if (balance + amount < 0) {
            cout << "【系统提示】交易失败：余额不足，储蓄账户不支持透支！" << endl;
            return false;
        }
        balance += amount;
        cout << "【系统提示】交易成功。当前余额: " << fixed << setprecision(2) << balance << endl;
        return true;
    }

    //保留一个纯虚函数，强制第三层实现不同的结息算法
    virtual void calculateInterest() = 0;
    void settleInterest() override = 0;
};

// 第三层：具体类 - 活期储蓄 (SavingAccount)

class SavingAccount : public DepositAccount {
private:
    double annualRate; // 年利率
public:
    SavingAccount(string acc, string name, double bal)
        : DepositAccount(acc, name, bal, 1), annualRate(0.0035) {} // 活期利率 0.35%

    void calculateInterest() override {
        double interest = balance * (annualRate / 12); // 按月结息
        balance += interest;
        cout << "【活期结息】账号: " << accountNumber << " 已结算利息: " << interest << endl;
    }

    void display() const override {
        cout << "------------------------------------------" << endl;
        cout << " 类型: 活期储蓄 | 账号: " << accountNumber << endl;
        cout << " 户名: " << ownerName << " | 余额: " << balance << " 元" << endl;
    }
    void settleInterest() override {
        calculateInterest();  // 调用已有的结息方法
    }
};

// 第三层：具体类 - 定期储蓄 (FixedAccount)

class FixedAccount : public DepositAccount {
private:
    int months;       // 存期
    double fixedRate; // 定期利率
public:
    FixedAccount(string acc, string name, double bal, int m)
        : DepositAccount(acc, name, bal, 2), months(m) {
        // 根据存期设置利率
        if (m >= 36) fixedRate = 0.0275;
        else if (m >= 12) fixedRate = 0.021;
        else fixedRate = 0.015;
    }

    void calculateInterest() override {
        double interest = balance * fixedRate * (months / 12.0);
        balance += interest;
        cout << "【定期结息】账号: " << accountNumber << " 存期满结算利息: " << interest << endl;
    }

    void display() const override {
        cout << "------------------------------------------" << endl;
        cout << " 类型: 定期储蓄 | 账号: " << accountNumber << endl;
        cout << " 户名: " << ownerName << " | 余额: " << balance << " | 存期: " << months << "月" << endl;
    }
    void settleInterest() override {
        calculateInterest();  // 调用已有的结息方法
    }
};

#endif