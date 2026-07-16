#ifndef USER_H
#define USER_H

#include <iostream>
#include <string>
#include <vector>

using namespace std;

class Person {
protected:
    string username;
    string password;
    string realName;
    int role;

public:
    Person(string u, string p, string n, int r)
        : username(u), password(p), realName(n), role(r) {}
    virtual ~Person() {}

    string getUsername() const { return username; }
    string getRealName() const { return realName; }
    int getRole() const { return role; }
    bool validatePassword(string p) const { return password == p; }
    virtual void showMenu() const = 0;

    friend ostream& operator<<(ostream& os, const Person& p) {
        os << p.username << " " << p.password << " " << p.realName << " " << p.role;
        return os;
    }
};

class BankAdmin : public Person {
public:
    BankAdmin(string u, string p, string n) : Person(u, p, n, 1) {}
    void showMenu() const override {
        cout << "\n╔══════════════════════════════════════════════════════════╗\n";
        cout << "║         银行后台管理系统 - 管理员 " << realName << "              ║\n";
        cout << "╠══════════════════════════════════════════════════════════╣\n";
        cout << "║  [1] 统计全行资产负债情况                                  ║\n";
        cout << "║  [2] 穿透查询特定用户信息                                  ║\n";
        cout << "║  [3] 批量利息结算                                          ║\n";
        cout << "║  [4] 查询所有用户及名下账户                                ║\n";
        cout << "║  [0] 退出登录                                              ║\n";
        cout << "╚══════════════════════════════════════════════════════════╝\n";
        cout << "管理指令: ";
    }
};

class Customer : public Person {
public:
    Customer(string u, string p, string n) : Person(u, p, n, 0) {}
    void showMenu() const override {
        cout << "\n╔══════════════════════════════════════════════════════════╗\n";
        cout << "║           个人网银系统 - 欢迎 " << realName << "               ║\n";
        cout << "╠══════════════════════════════════════════════════════════╣\n";
        cout << "║  [1] 查询名下所有账户资产                                  ║\n";
        cout << "║  [2] 办理存款/贷款业务                                     ║\n";
        cout << "║  [3] 办理取款/还贷业务                                     ║\n";
        cout << "║  [4] 查询历史交易流水                                      ║\n";
        cout << "║  [5] 自主在线申请开卡                                      ║\n";
        cout << "║  [6] 转账业务                                              ║\n";
        cout << "║  [0] 安全退出登录                                          ║\n";
        cout << "╚══════════════════════════════════════════════════════════╝\n";
        cout << "业务选择: ";
    }
};

#endif