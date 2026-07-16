#ifndef BANKSYSTEM_H
#define BANKSYSTEM_H
#include <vector>
#include <iostream>
#include <string>
#include <iomanip>
#include <algorithm>
#include <random>
#include <ctime>
#include <limits>
#include <thread> 
#include <chrono>
#include <direct.h>
#include <cstdlib>   
#include "User.h"
#include "BaseAccount.h"
#include "DepositAccount.h"
#include "LoanAccount.h"
#include "StorageManager.h"

using namespace std;

class BankSystem {
private:
    // --- 核心数据成员 ---
    vector<Person*> users;           // 系统全局注册用户数据库
    vector<BaseAccount*> accounts;   // 全行金融账户索引列表
    Person* currentUser;             // 当前在线会话的授权用户指针

    

    /*
     精准匹配：根据银行物理账号检索内存对象
     8位标准账号
     */
    BaseAccount* findAccount(const string& accNum) {
        if (accNum.empty()) return nullptr;
        auto it = find_if(accounts.begin(), accounts.end(), [&](BaseAccount* a) {
            return a && a->getAccountNumber() == accNum;
            });
        return (it != accounts.end()) ? *it : nullptr;
    }

    /*
     唯一性约束：校验用户名是否已被占用
     */
    bool isUsernameTaken(const string& uname) {
        for (const auto& u : users) {
            if (u && u->getUsername() == uname) return true;
        }
        return false;
    }

    /*
     核心算法：生成全行唯一的8位数字账号
     符合 '666XXXXX' 格式的唯一字符串
     */
    string generateAccountNumber() {
        static mt19937 rng(static_cast<unsigned int>(time(0)));
        uniform_int_distribution<int> dist(10000, 99999);
        string newAcc;
        while (true) {
            newAcc = "666" + to_string(dist(rng));
            if (findAccount(newAcc) == nullptr) break;
        }
        return newAcc;
    }

    /*
     清理输入流缓冲区及错误标志
     */
    void clearInput() {
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    /*
     清屏函数
     */
    void clearScreen() {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }

    /*
     等待用户按键继续
     */
    void waitForKey() {
        cout << "\n  [按任意键继续...]";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cin.get();
    }

    /*
     格式化输出金额（带符号）
     */
    void printMoney(double amount) {
        if (amount < 0) {
            cout << "-￥" << fixed << setprecision(2) << -amount;
        }
        else {
            cout << "￥" << fixed << setprecision(2) << amount;
        }
    }

    /*
     UI设计：打印标准化的装饰分割线
     */
    void printHeader(const string& title) {
        clearScreen();
        cout << "\n" << setfill('=') << setw(60) << "=" << endl;
        cout << setfill(' ') << "  ★  " << title << "  ★  " << endl;
        cout << setfill('=') << setw(60) << "=" << setfill(' ') << endl;
    }

    void printLine(char c = '─', int len = 60) {
        cout << string(len, c) << endl;
    }

    /*
     模拟系统处理动画
     */
    void simulateProcessing(const string& msg) {
        cout << " >> " << msg;
        for (int i = 0; i < 3; ++i) {
            this_thread::sleep_for(chrono::milliseconds(200));
            cout << ".";
        }
        cout << " [完成]" << endl;
    }

public:
   
    BankSystem() : currentUser(nullptr) {
        // 1. 确保数据目录存在，防止后续文件操作失败
        _mkdir("data");

        // 2. 依次加载用户、账户和流水数据
        StorageManager::loadUsers("data/users.txt", users);
        StorageManager::loadAccounts("data/accounts.txt", accounts);
        StorageManager::loadAllLogs("data/logs.txt", accounts);

        // 3. 自动初始化逻辑：如果数据库中没有任何用户
        if (users.empty()) {
            // 创建默认管理员账号
            users.push_back(new BankAdmin("admin", "123456", "系统管理员"));
            StorageManager::saveToFile("data/users.txt", users);

            // 直接输出提示信息，不使用 printHeader避免清屏
            cout << "\n";
            cout << "╔════════════════════════════════════════════════════════════╗\n";
            cout << "║                    【系统首次运行】                        ║\n";
            cout << "╠════════════════════════════════════════════════════════════╣\n";
            cout << "║  检测到首次运行，已自动生成默认管理员账号：                ║\n";
            cout << "║                                                             ║\n";
            cout << "║      账号: admin                                            ║\n";
            cout << "║      密码: 123456                                          ║\n";
            cout << "║                                                             ║\n";
            cout << "║  请妥善保管以上信息，首次登录后建议修改密码！              ║\n";
            cout << "╚════════════════════════════════════════════════════════════╝\n";
            cout << "\n  [按任意键继续...]";
            cin.get();  // 等待用户按键
        }
    }

    /*
     析构函数：确保内存零泄漏并强制执行冷备份
     */
    ~BankSystem() {
        // 1. 强制数据持久化到本地磁盘
        StorageManager::saveToFile("data/users.txt", users);
        StorageManager::saveToFile("data/accounts.txt", accounts);
        StorageManager::saveAllLogs("data/logs.txt", accounts);

        // 2. 迭代释放堆内存资源
        for (auto u : users) { if (u) delete u; }
        for (auto a : accounts) { if (a) delete a; }

        users.clear();
        accounts.clear();
        currentUser = nullptr;
    }

    /*
     业务：新用户数字化实名注册
     */
    void registerUser() {
        string uname, pwd, confirmPwd, realName;
        printHeader("用户注册中心 / User Registration");

        while (true) {
            cout << " > 请设置唯一登录账号: "; cin >> uname;
            if (isUsernameTaken(uname)) {
                cout << " [提示] 此用户名已被他人注册，请重试。" << endl;
            }
            else if (uname.length() < 3) {
                cout << " [错误] 用户名长度需至少3位。" << endl;
            }
            else break;
        }

        while (true) {
            cout << " > 请输入高强度密码: "; cin >> pwd;
            if (pwd.length() < 6) {
                cout << " [提示] 为了账户安全，密码不能少于6位。" << endl;
                continue;
            }
            cout << " > 再次确认您的密码: "; cin >> confirmPwd;
            if (pwd != confirmPwd) {
                cout << " [警告] 两次输入的密码不匹配。" << endl;
            }
            else break;
        }

        cout << " > 请输入您的法律实名: "; cin >> realName;

        // 实例化并持久化
        Person* newUser = new Customer(uname, pwd, realName);
        users.push_back(newUser);
        StorageManager::saveToFile("data/users.txt", users);

        simulateProcessing("正在写入加密数据库");
        cout << " >> 恭喜！" << realName << " 阁下，您的身份已成功录入系统。" << endl;
        waitForKey();
    }

    /*
     业务：双重身份验证系统
     */
    bool login() {
        string uname, pwd;
        printHeader("银行核心系统 - 安全登录界面");

        cout << "\n  ┌────────────────────────────────────────┐\n";
        cout << "  │        欢迎使用银行综合业务系统        │\n";
        cout << "  │         Bank Integrated System         │\n";
        cout << "  └────────────────────────────────────────┘\n\n";

        cout << "  [1] 身份认证 (Authorized Login)" << endl;
        cout << "  [2] 快速开户 (Instant Registration)" << endl;
        cout << "  [0] 系统关闭 (Shutdown)" << endl;
       
        cout << "  请输入指令 [0-2]: ";

        int op;
        if (!(cin >> op)) { clearInput(); return false; }

        if (op == 0) {
            simulateProcessing("数据同步中");
            cout << "\n  ╔════════════════════════════════════╗\n";
            cout << "  ║    感谢使用，系统已安全关闭！      ║\n";
            cout << "  ╚════════════════════════════════════╝\n";
            exit(0);
        }
        if (op == 2) {
            registerUser();
            return false;
        }
        if (op != 1) return false;

        cout << "\n  ┌────────── 登录验证 ──────────┐\n";
        cout << "  │  [User ID ]: "; cin >> uname;
        cout << "  │  [Password]: "; cin >> pwd;
        cout << "  └───────────────────────────────┘\n";

        for (auto u : users) {
            if (u && u->getUsername() == uname && u->validatePassword(pwd)) {
                currentUser = u;
                simulateProcessing("身份合法性扫描");
                cout << "\n  ╔════════════════════════════════════╗\n";
                cout << "  ║  认证通过！欢迎 " << u->getRealName();
                if (u->getRole() == 1) cout << " (管理员)";
                else cout << " (尊贵客户)";
                cout << "  ║\n";
                cout << "  ╚════════════════════════════════════╝\n";
                waitForKey();
                return true;
            }
        }
        cout << "\n  [!] 拒绝访问：账号或密码校验失败。\n";
        waitForKey();
        return false;
    }

 //系统主循环
    void run() {
        while (true) {
            if (!currentUser) {
                if (!login()) continue;
            }

            clearScreen();
            currentUser->showMenu();
            int choice;
            cout << " 请选择业务操作: ";
            if (!(cin >> choice)) {
                clearInput();
                cout << " [!] 警告：请输入有效的数字指令。" << endl;
                waitForKey();
                continue;
            }

            if (choice == 0) {
                simulateProcessing("正在登出并加密会话");
                cout << " >> 已安全退出，" << currentUser->getRealName() << "，再见！" << endl;
                currentUser = nullptr;
                waitForKey();
                continue;
            }

            try {
                if (currentUser->getRole() == 1)
                    adminProcess(choice);
                else
                    customerProcess(choice);
                waitForKey();
            }
            catch (...) {
                cout << " [!] 系统异常：捕获到未处理的业务逻辑错误。" << endl;
                waitForKey();
            }
        }
    }

   
    void adminProcess(int choice) {
        switch (choice) {
        case 1: { // 全行财务状况审计
            double totalSavings = 0.0, totalLoans = 0.0;
            int activeAccounts = 0;
            for (auto acc : accounts) {
                if (!acc) continue;
                double bal = acc->getBalance();
                if (bal >= 0) totalSavings += bal;
                else totalLoans += bal;
                activeAccounts++;
            }
            printHeader("年度财务平衡表与宏观统计");
            cout << "\n  ┌─────────── 银行财务报表 ───────────┐\n";
            cout << "  │  活跃账户总数: " << left << setw(20) << activeAccounts << "│\n";
            cout << "  │  客户存款总额: " << setw(20) << fixed << setprecision(2) << totalSavings << "│\n";
            cout << "  │  贷款余额总计: " << setw(20) << -totalLoans << "│\n";
            cout << "  │  净资本头寸  : " << setw(20) << (totalSavings + totalLoans) << "│\n";
            cout << "  └────────────────────────────────────┘\n";
            break;
        }
        case 2: { // 用户资产精准透视
            string target;
            cout << " > 请输入待查询的用户名: "; cin >> target;
            printHeader("账户穿透查询结果 - " + target);
            bool found = false;
            for (auto acc : accounts) {
                if (acc && acc->getOwnerName() == target) {
                    acc->display();
                    found = true;
                }
            }
            if (!found) cout << "\n  >> 未匹配到该名下的任何活跃银行卡。\n";
            break;
        }
        case 3: { // 批处理利息结算
            simulateProcessing("正在计算全行利息");
            int settledCount = 0;
            for (auto acc : accounts) {
                if (acc) {
                    acc->settleInterest();
                    settledCount++;
                }
            }
            cout << "\n  >> 批处理任务执行完毕，已为 " << settledCount << " 个账户结算利息。" << endl;
            // 结算后余额已改变，立即保存账户数据
            StorageManager::saveToFile("data/accounts.txt", accounts);
            break;
        }
        case 4: { // 查询所有用户及名下账户
            printHeader("所有用户及名下账户一览");

            // 统计信息
            int totalUsers = users.size();
            int totalAccounts = accounts.size();
            int usersWithAccounts = 0;

            cout << "\n  ┌─────────────────────────────────────────────────────────────┐\n";
            cout << "  │                      系统用户总览                            │\n";
            cout << "  ├─────────────────────────────────────────────────────────────┤\n";
            cout << "  │  注册用户总数: " << left << setw(38) << totalUsers << "│\n";
            cout << "  │  银行账户总数: " << setw(38) << totalAccounts << "│\n";
            cout << "  └─────────────────────────────────────────────────────────────┘\n";

            // 遍历所有用户
            for (auto user : users) {
                if (!user) continue;

                string username = user->getUsername();
                string realName = user->getRealName();
                int role = user->getRole();
                string roleStr = (role == 1) ? "管理员" : "普通客户";

                cout << "\n  ╔═══════════════════════════════════════════════════════════════╗\n";
                cout << "  ║  用户: " << username << " (" << realName << ") - " << roleStr;
                // 补齐空格使边框对齐
                int padding = 48 - (username.length() + realName.length() + roleStr.length() + 4);
                for (int i = 0; i < padding; i++) cout << " ";
                cout << "║\n";
                cout << "  ╠═══════════════════════════════════════════════════════════════╣\n";

                // 查找该用户下的所有账户
                int accountCount = 0;
                double totalBalance = 0;

                for (auto acc : accounts) {
                    if (acc && acc->getOwnerName() == username) {
                        accountCount++;
                        double bal = acc->getBalance();
                        totalBalance += bal;

                        // 显示账户信息
                        cout << "  ║    ";
                        acc->display();
                    }
                }

                if (accountCount == 0) {
                    cout << "  ║     该用户暂无任何银行账户                          \n";
                }

                cout << "  ╠───────────────────────────────────────────────────────────────╣\n";
                cout << "  ║    账户数量: " << accountCount << " 个";
                // 补齐空格
                int padding2 = 48 - (to_string(accountCount).length() + 7);
                for (int i = 0; i < padding2; i++) cout << " ";
                cout << "║\n";
                cout << "  ║    资产总计: ";
                printMoney(totalBalance);
                // 补齐空格
                int padding3 = 44 - (to_string(totalBalance).length() + 2);
                for (int i = 0; i < padding3; i++) cout << " ";
                cout << "║\n";
                cout << "  ╚═══════════════════════════════════════════════════════════════╝\n";

                if (accountCount > 0) usersWithAccounts++;
            }

            // 额外统计信息
            cout << "\n  ┌─────────────────────────────────────────────────────────────┐\n";
            cout << "  │  拥有账户的用户数: " << left << setw(33) << usersWithAccounts << "│\n";
            cout << "  │  无账户的用户数: " << setw(33) << (totalUsers - usersWithAccounts) << "│\n";
            cout << "  └─────────────────────────────────────────────────────────────┘\n";

            break;
        }
        default:
            cout << "\n  [提示] 该功能在当前 Enterprise 版本中暂未开放。\n";
        }
    }
   /*
  模块：零售客户业务操作流程
  */
    void customerProcess(int choice) {
        string accNum, targetAcc;
        double amount;
        BaseAccount* acc = nullptr;

        switch (choice) {
        case 1: { // 个人财务全景展示
            printHeader("我的资产全景图 (My Finance)");
            int count = 0;
            double totalAssets = 0;

            cout << "\n  ┌─────────── 账户列表 ───────────┐\n";
            for (auto a : accounts) {
                if (a && a->getOwnerName() == currentUser->getUsername()) {
                    a->display();
                    totalAssets += a->getBalance();
                    count++;
                }
            }
            cout << "  └────────────────────────────────┘\n";

            if (count == 0) {
                cout << "\n  >> 您名下尚无银行账户，请先执行开户申请。\n";
            }
            else {
                cout << "\n  ┌────────────────────────────────┐\n";
                cout << "  │  总资产: ";
                printMoney(totalAssets);
                cout << "                      │\n";
                cout << "  │  账户数量: " << count << " 个                        │\n";
                cout << "  └────────────────────────────────┘\n";
            }
            break;
        }
        case 2: { // 现金存款业务
            printHeader("现金存款业务");
            cout << "  > 操作账号: "; cin >> accNum;
            acc = findAccount(accNum);
            if (acc && acc->getOwnerName() == currentUser->getUsername()) {
                cout << "  > 交易金额: "; cin >> amount;
                if (amount <= 0) {
                    cout << "\n  [错误] 金额必须大于零。\n";
                }
                else {
                    int accType = acc->getAccountType();
                    bool success = false;
                    string transType;

                    if (accType == 1 || accType == 2) { // 活期或定期存款
                        acc->deposit(amount);
                        success = true;
                        transType = "存款";
                    }
                    else if (accType == 3) { // 贷款账户申请贷款
                        LoanAccount* loanAcc = dynamic_cast<LoanAccount*>(acc);
                        if (loanAcc == nullptr) {
                            cout << "\n  [错误] 账户类型转换失败。\n";
                            break;
                        }
                        double currentBalance = acc->getBalance();      // 当前余额
                        double loanLimit = loanAcc->getLoanLimit();    // 贷款限额
                        // 申请贷款 amount 元后，新余额 = currentBalance - amount
                        double newBalance = currentBalance - amount;
                        if (newBalance < loanLimit) {
                            cout << "\n  [错误] 申请贷款后将超过贷款限额（限额：" << loanLimit << " 元）！\n";
                            break;
                        }
                        success = acc->executeTransaction(-amount);
                        transType = "申请贷款";
                        if (success) {
                            acc->recordTransaction("申请贷款", -amount);
                        }
                    }
                    else {
                        cout << "\n  [错误] 未知账户类型。\n";
                        break;
                    }

                    if (success) {
                        simulateProcessing("资金清算中");
                        cout << "\n  交易成功！\n";
                        cout << "  ┌────────────────────────────────┐\n";
                        cout << "  │  交易后余额: ";
                        printMoney(acc->getBalance());
                        cout << "          │\n";
                        cout << "  └────────────────────────────────┘\n";
                        StorageManager::saveToFile("data/accounts.txt", accounts);
                    }
                }
            }
            else cout << "\n  [鉴权错误] 无法操作此账号或账号不存在。\n";
            break;
        }
        case 3: { // 取现及债务归还业务
            printHeader("取款/还款业务");
            cout << "  > 操作账号: "; cin >> accNum;
            acc = findAccount(accNum);
            if (acc && acc->getOwnerName() == currentUser->getUsername()) {
                cout << "  > 交易执行额度: "; cin >> amount;
                if (amount <= 0) {
                    cout << "\n  [错误] 交易额必须为正数。\n";
                    break;
                }

                int accType = acc->getAccountType();  
                bool success = false;
                string transType;

                if (accType == 1 || accType == 2) { // 活期或定期取款
                    success = acc->executeTransaction(-amount);
                    transType = "取款";
                }
                else if (accType == 3) { // 贷款账户还款
                    success = acc->executeTransaction(amount);  // 注意这里是正数
                    transType = "还款";
                }
                else {
                    cout << "\n  [错误] 未知账户类型。\n";
                    break;
                }

                if (success) {
                    acc->recordTransaction(transType, (accType == 3) ? amount : -amount);
                    simulateProcessing("执行资金支取");
                    cout << "\n  交易成功！\n";
                    StorageManager::saveToFile("data/accounts.txt", accounts);
                }
            }
            else cout << "\n  [鉴权错误] 账号身份校验未通过。\n";
            break;
        }
        case 4: { // 电子账单审计
            printHeader("电子回单与历史交易流水");
            cout << "  > 待查询账号: "; cin >> accNum;
            acc = findAccount(accNum);
            if (acc && acc->getOwnerName() == currentUser->getUsername()) {
                cout << "\n  ┌─────────────────────────────────────────────────────────────────┐\n";
                cout << "  │ 交易时间                   摘要           金额          余额  │\n";
                cout << "  ├─────────────────────────────────────────────────────────────────┤\n";
                for (const auto& log : acc->getHistory()) {
                    cout << "  │ " << left << setw(22) << log.timeStr
                        << setw(14) << log.type
                        << right << setw(12) << fixed << setprecision(2) << log.amount
                        << setw(14) << log.postBalance << "  │\n";
                }
                cout << "  └─────────────────────────────────────────────────────────────────┘\n";
                cout << "\n   当前共 " << acc->getHistory().size() << " 条交易记录\n";
            }
            else cout << "\n  [权限错误] 无法获取此账号的隐私数据。\n";
            break;
        }
        case 5: { // 数字化开户申请
            printHeader("新业务申领 (New Account)");
            cout << "\n  ┌─────────── 账户类型 ───────────┐\n";
            cout << "  │  [1] 活期储蓄卡 (Flexible)      │\n";
            cout << "  │  [2] 定期存单 (Fixed)           │\n";
            cout << "  │  [3] 信用贷款 (Loan)            │\n";
            cout << "  └────────────────────────────────┘\n";
            cout << "  请输入申请类型: ";
            int t; cin >> t;
            if (t < 1 || t > 3) { cout << "\n  >> 已取消申请。\n"; break; }

            string nAcc = generateAccountNumber();
            if (t == 1) accounts.push_back(new SavingAccount(nAcc, currentUser->getUsername(), 0.0));
            else if (t == 2) accounts.push_back(new FixedAccount(nAcc, currentUser->getUsername(), 0.0, 12));
            else if (t == 3) accounts.push_back(new BusinessLoanAccount(nAcc, currentUser->getUsername(), 0.0, -50000.0));

            simulateProcessing("银行后台审核中");
            cout << "\n  ┌────────────────────────────────┐\n";
            cout << "  │   审核通过！                   │\n";
            cout << "  │  您的新卡号为: " << nAcc << "      │\n";
            cout << "  └────────────────────────────────┘\n";
            StorageManager::saveToFile("data/accounts.txt", accounts);
            break;
        }
        case 6: { // 内部转账系统
            printHeader("内部转账系统");
            cout << "  > 转出账号: "; cin >> accNum;
            BaseAccount* src = findAccount(accNum);
            if (src && src->getOwnerName() == currentUser->getUsername()) {
                // 检查转出账户是否为活期
                if (src->getAccountType() != 1) {
                    cout << "\n  [!] 错误：仅支持活期账户作为转出账户！\n";
                    break;
                }

                cout << "  > 接收方账号: "; cin >> targetAcc;
                BaseAccount* dest = findAccount(targetAcc);
                if (!dest) { cout << "\n  [!] 错误：找不到接收方账号。\n"; break; }

                // 检查转入账户是否为活期
                if (dest->getAccountType() != 1) {
                    cout << "\n  [!] 错误：仅支持活期账户作为转入账户！\n";
                    break;
                }

                cout << "  > 转账金额: "; cin >> amount;
                cout << "\n  ┌────────── 转账确认 ──────────┐\n";
                cout << "  │  转出方: " << src->getAccountNumber() << "\n";
                cout << "  │  转入方: " << dest->getAccountNumber() << "\n";
                cout << "  │  金额: ";
                printMoney(amount);
                cout << "\n";
                cout << "  └───────────────────────────────┘\n";
                cout << "  确认转账？(1-确认/0-取消): ";
                int confirm; cin >> confirm;

                if (confirm == 1 && amount > 0 && src->executeTransaction(-amount)) {
                    dest->deposit(amount);
                    src->recordTransaction("转账至 " + targetAcc, -amount);
                    dest->recordTransaction("收到转账 " + accNum, amount);
                    simulateProcessing("正在执行全额转账清算");
                    cout << "\n  转账交易成功！\n";
                    // 立即保存账户数据到文件
                    StorageManager::saveToFile("data/accounts.txt", accounts);
                }
                else cout << "\n  [!] 交易失败：余额不足、金额非法或已取消。\n";
            }
            else cout << "\n  [!] 鉴权失败：源账号所有权校验未通过。\n";
            break;
        }
        default:
            cout << "\n  [!] 系统提示：指令无效，请参阅菜单重新输入。\n";
        }
    }
};

#endif