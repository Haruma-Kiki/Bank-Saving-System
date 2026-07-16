#ifndef STORAGEMANAGER_H
#define STORAGEMANAGER_H

#include <fstream>
#include <vector>
#include <sstream>
#include <direct.h>  // 添加用于创建目录
#include "BaseAccount.h"
#include "User.h"

class StorageManager {
public:
    template <typename T>
    static void saveToFile(const string& filename, const vector<T*>& dataList) {
        ofstream outFile(filename, ios::out | ios::trunc);
        if (!outFile) return;
        for (auto item : dataList) {
            outFile << *item << endl;
        }
        outFile.close();
    }

    // 保存日志：采用覆盖模式，每次保存时保留历史记录
    static void saveAllLogs(const string& filename, const vector<BaseAccount*>& accounts) {
        ofstream outFile(filename, ios::out | ios::trunc);
        if (!outFile) {
            // 如果无法打开文件，尝试创建目录后重试
            _mkdir("data");
            outFile.open(filename, ios::out | ios::trunc);
            if (!outFile) return;
        }
        for (auto acc : accounts) {
            if (!acc) continue;
            for (const auto& log : acc->getHistory()) {
                // 格式：账号 时间 类型 金额 余额
                outFile << log.accNum << "|" << log.timeStr << "|"
                    << log.type << "|" << log.amount << "|" << log.postBalance << endl;
            }
        }
        outFile.close();
    }

    //保存单条日志,实时保存，防止异常退出丢失数据
    static void appendLog(const string& filename, const TransactionRecord& log) {
        // 确保data目录存在
        _mkdir("data");

        ofstream outFile(filename, ios::out | ios::app);
        if (!outFile) {
            // 如果打开失败，尝试创建文件
            outFile.open(filename, ios::out | ios::app);
            if (!outFile) return;
        }
        outFile << log.accNum << "|" << log.timeStr << "|"
            << log.type << "|" << log.amount << "|" << log.postBalance << endl;
        outFile.close();
    }

    // 加载日志到内存
    static void loadAllLogs(const string& filename, vector<BaseAccount*>& accounts) {
        ifstream inFile(filename);
        if (!inFile) {
            // 文件不存在，静默返回，不报错
            return;
        }
        string line;
        while (getline(inFile, line)) {
            // 跳过空行
            if (line.empty()) continue;

            // 使用 '|' 作为分隔符，避免时间字符串中的空格导致解析错误
            stringstream ss(line);
            string accNum, timeStr, type, amountStr, postBalStr;

            if (getline(ss, accNum, '|') &&
                getline(ss, timeStr, '|') &&
                getline(ss, type, '|') &&
                getline(ss, amountStr, '|') &&
                getline(ss, postBalStr, '|')) {

                try {
                    double amount = stod(amountStr);
                    double postBal = stod(postBalStr);

                    // 寻找对应的内存账户对象
                    for (auto acc : accounts) {
                        if (acc && acc->getAccountNumber() == accNum) {
                            TransactionRecord tr = { timeStr, accNum, type, amount, postBal };
                            acc->addHistoryDirectly(tr);
                            break;
                        }
                    }
                }
                catch (...) {
                    // 解析失败，跳过该行
                    continue;
                }
            }
        }
        inFile.close();
    }

    static void loadUsers(const string& filename, vector<Person*>& users) {
        ifstream inFile(filename);
        if (!inFile) return;
        string line;
        while (getline(inFile, line)) {
            stringstream ss(line);
            string u, p, n; int r;
            if (ss >> u >> p >> n >> r) {
                if (r == 1) users.push_back(new BankAdmin(u, p, n));
                else users.push_back(new Customer(u, p, n));
            }
        }
        inFile.close();
    }

    static void loadAccounts(const string& filename, vector<BaseAccount*>& accounts) {
        ifstream inFile(filename);
        if (!inFile) return;
        string line;
        while (getline(inFile, line)) {
            stringstream ss(line);
            string accNum, name; double bal; int type;
            if (ss >> accNum >> name >> bal >> type) {
                if (type == 1) {
                    accounts.push_back(new SavingAccount(accNum, name, bal));
                }
                else if (type == 2) {
                    int term = 12;  // 默认值
                    ss >> term;
                    accounts.push_back(new FixedAccount(accNum, name, bal, term));
                }
                else if (type == 3) {
                    double limit = -50000.0;  // 默认限额 -50000
                    if (limit >= 0) limit = -50000.0;
                    accounts.push_back(new BusinessLoanAccount(accNum, name, bal, limit));
                }
            }
        }
        inFile.close();
    }
};

#endif