#ifndef LOANACCOUNT_H
#define LOANACCOUNT_H

#include "BaseAccount.h"


// 第二层：贷款账户抽象类 (LoanAccount)

class LoanAccount : public BaseAccount {
protected:
    double loanLimit; // 贷款限额（存为负数，例如 -50000 代表最多欠 5万）

public:
    LoanAccount(string acc, string name, double bal, double limit)
        : BaseAccount(acc, name, bal, 3), loanLimit(limit) {}

    virtual ~LoanAccount() {}

    // 封装：获取贷款额度
    double getLoanLimit() const { return loanLimit; }

    // 多态逻辑：贷款账户的交易规则
    // amount 为负代表借钱，为正代表还钱
    bool executeTransaction(double amount) override {
        // 如果余额 + 交易金额小于贷款限额，说明超支了
        if (balance + amount < loanLimit) {
            cout << "【系统提示】交易失败：该操作将超过您的贷款限额 (" << loanLimit << ")！" << endl;
            return false;
        }
        balance += amount;
        cout << "【系统提示】交易成功。当前账户余额/欠款: " << balance << " 元。" << endl;
        return true;
    }

    // 纯虚函数：留给第三层实现具体的计息方式
    virtual void applyInterest() = 0;
    void settleInterest() override = 0;
};

// 第三层：具体类 - 商业贷款账户 (BusinessLoanAccount)

class BusinessLoanAccount : public LoanAccount {
private:
    double monthlyInterestRate; // 月利率

public:
    BusinessLoanAccount(string acc, string name, double bal, double limit)
        : LoanAccount(acc, name, bal, limit), monthlyInterestRate(0.005) {} // 默认月息 0.5%

    // 实现结息：如果余额为负（欠款），则产生利息
    void applyInterest() override {
        if (balance < 0) {
            double interest = balance * monthlyInterestRate; // 负数利息
            balance += interest; // 欠款增加
            cout << "【贷款计息】账号: " << accountNumber << " 产生本月利息: " << -interest << " 元。" << endl;
        }
    }

    // 实现显示详情
    void display() const override {
        cout << "------------------------------------------" << endl;
        cout << " 类型: 商业贷款 | 账号: " << accountNumber << endl;
        cout << " 户名: " << ownerName << " | 余额(负值为欠款): " << balance
            << " | 贷款限额: " << loanLimit << endl;
        cout << "------------------------------------------" << endl;
    }

    // 运算符重载：为了支持写入文件时保存限额字段
   
    friend ostream& operator<<(ostream& os, const BusinessLoanAccount& acc) {
        // 先调用基类的信息，再补上限额
        os << (const BaseAccount&)acc << " " << acc.loanLimit;
        return os;
    }
    void settleInterest() override {
        applyInterest();  // 调用已有的计息方法
    }
};

#endif
