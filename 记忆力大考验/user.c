#include"user.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define USERS_FILENAME "users.dat"    // 保存用户信息的文件名
#define MAX_USERS 100                 // 最大支持的用户数量

// 本文件内部使用的函数声明（静态，不导出）
static int LoadUsers(User users[], int* count);                         // 从文件加载用户
static int SaveUsers(const User users[], int count);                    // 将用户数组保存到文件
static int FindUserIndex(const User users[], int count, const char* name); // 根据用户名查找索引
static int PasswordStrength(const char* pwd);                           // 检测密码安全级别
static int SaveSingleUser(const User* u);                               // 保存/更新单个用户到文件

/*
 函数: LoadUsers
 作用: 从 USERS_FILENAME 加载所有用户到 users 数组
 参数:
   users - 输出数组，接收加载到的用户数据
   count - 输出，返回加载到的用户数量
 返回:
   0 成功，-1 文件打开失败（但 count 会设为 0）
 注: 每个 User 的字段按照 game.h 中定义的大小处理
*/
static int LoadUsers(User users[], int* count) {
    // users: 输出缓冲区，用于存放读取到的用户
    // count: 输出参数，返回实际读取到的用户数量
    FILE* fp = fopen(USERS_FILENAME, "rb");
    if (!fp) {
        *count = 0; // 文件不存在或无法打开，认为当前无用户
        return -1;
    }

    // 读取用户记录直到文件末尾或达到 MAX_USERS
    int idx = 0;
    while (idx < MAX_USERS && fread(&users[idx], sizeof(User), 1, fp) == 1) {
        idx++;
    }
    *count = idx;
    fclose(fp);
    return 0;
}

/*
 函数: SaveUsers
 作用: 将 users[0..count-1] 写入 USERS_FILENAME（覆盖写入）
 参数:
   users - 输入数组，包含要保存的用户数据
   count - 要保存的用户数量
 返回:
   0 成功，-1 文件写入失败
*/
static int SaveUsers(const User users[], int count) {
    FILE* fp = fopen(USERS_FILENAME, "wb");
    if (!fp) return -1;
    if (count > 0) {
        size_t written = fwrite(users, sizeof(User), (size_t)count, fp);
        if (written != (size_t)count) {
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);
    return 0;
}

/*
 函数: FindUserIndex
 作用: 在 users 数组中查找 username 相等的用户索引
 参数:
   users - 用户数组
   count - 数组长度
   name  - 要查找的用户名（以 '\0' 结尾）
 返回:
   >=0 找到的索引； -1 未找到
*/
static int FindUserIndex(const User users[], int count, const char* name) {
    for (int i = 0; i < count; ++i) {
        if (strcmp(users[i].username, name) == 0) return i;
    }
    return -1;
}

/*
 函数: PasswordStrength
 作用: 对密码进行安全性评估（按照作业要求分级）
 参数:
   pwd - 要检测的密码字符串
 返回:
   0 - 不安全（长度 < 6）
   1 - 不安全（只有 1 类字符）
   2 - 中度安全（包含 2 类字符）
   3 - 安全（包含 3 类或更多字符）
 说明:
   字符类别定义为：数字、大写字母、小写字母、其它符号（最多四类）
*/
static int PasswordStrength(const char* pwd) {
    int len = (int)strlen(pwd);
    if (len < 6) return 0; // 过短直接不安全

    int hasDigit = 0;    // 是否包含数字
    int hasLower = 0;    // 是否包含小写字母
    int hasUpper = 0;    // 是否包含大写字母
    int hasOther = 0;    // 是否包含其他符号

    for (int i = 0; pwd[i] != '\0'; ++i) {
        unsigned char c = (unsigned char)pwd[i];
        if (isdigit(c)) hasDigit = 1;
        else if (islower(c)) hasLower = 1;
        else if (isupper(c)) hasUpper = 1;
        else hasOther = 1;
    }
    int classes = hasDigit + hasLower + hasUpper + hasOther;
    if (classes <= 1) return 1;
    if (classes == 2) return 2;
    return 3; // classes >= 3
}

/*
 函数: SaveSingleUser
 作用: 将单个用户记录保存（如果用户名存在则更新，否则追加）
 参数:
   u - 要保存的用户结构体（username, password, best_score）
 返回:
   0 成功，-1 失败
 说明:
   该函数会加载全部用户、在内存中更新或追加、然后覆盖写回文件
*/
static int SaveSingleUser(const User* u) {
    User users[MAX_USERS];    // 本地缓冲区，用于加载/更新所有用户
    int count = 0;           // 当前用户数量
    LoadUsers(users, &count);

    int idx = FindUserIndex(users, count, u->username);
    if (idx >= 0) {
        // 更新已有用户信息（覆盖）
        users[idx] = *u;
    }
    else {
        if (count >= MAX_USERS) return -1; // 达到上限
        users[count++] = *u;
    }
    return SaveUsers(users, count);
}

/*
 函数: Register
 作用: 向系统注册一个新用户（带密码安全检测并保存到文件）
 参数:
   u - 输出参数，注册成功后填充为新用户信息
 返回:
   无（成功后会打印提示并保存到文件）
 注意:
   如果用户名已存在则提示失败，需重试
*/
void Register(User* u) {
    // 临时缓冲区用于加载已有用户并检查重复
    User users[MAX_USERS]; // 加载使用的用户数组
    int count = 0;         // 当前用户数量
    LoadUsers(users, &count);

    char usernameBuf[20];  // 输入用户名缓冲（含终止符）
    char passwordBuf[20];  // 输入密码缓冲（含终止符）

    while (1) {
        printf("--- 用户注册 ---\n");
        printf("请输入用户名 (不超过19个字符): ");
        scanf_s("%19s", usernameBuf, (unsigned)_countof(usernameBuf));
        usernameBuf[sizeof(usernameBuf) - 1] = '\0';

        // 检查用户名是否已存在
        if (FindUserIndex(users, count, usernameBuf) != -1) {
            printf("该用户名已存在，请更换用户名。\n");
            continue;
        }

        printf("请输入密码 (不超过19个字符): ");
        scanf_s("%19s", passwordBuf, (unsigned)_countof(passwordBuf));
        passwordBuf[sizeof(passwordBuf) - 1] = '\0';

        // 密码强度检测并给出提示（不强制拒绝）
        int strength = PasswordStrength(passwordBuf);
        if (strength == 0) {
            printf("密码评估: 不安全（长度小于6）。建议使用更长密码。\n");
        }
        else if (strength == 1) {
            printf("密码评估: 不安全（只有一种字符类型）。建议混合使用数字/大小写/符号。\n");
        }
        else if (strength == 2) {
            printf("密码评估: 中度安全。\n");
        }
        else {
            printf("密码评估: 安全。\n");
        }

        // 将新用户追加并持久化
        User newUser;                // 新用户对象（将写入文件）
        memset(&newUser, 0, sizeof(newUser));
        /* 将 strncpy 替换为 strcpy_s 以消除 MSVC 的 C4996 警告 */
        strcpy_s(newUser.username, sizeof(newUser.username), usernameBuf);
        strcpy_s(newUser.password, sizeof(newUser.password), passwordBuf);
        newUser.best_score = 0.0f;   // 初始成绩为 0 （或用特殊值表示未完成）

        // 保存到文件
        if (SaveSingleUser(&newUser) == 0) {
            // 返回给调用者
            *u = newUser;
            printf("注册成功！已保存用户信息。\n");
            return;
        }
        else {
            printf("保存用户信息失败（可能用户数已达上限或文件写入错误）。\n");
            return;
        }
    }
}

/*
 函数: Login
 作用: 向系统登录已有用户（从文件加载比对）
 参数:
   u - 输出参数，登录成功后填充为该用户信息
 返回:
   1 登录成功
   0 登录失败（尝试次数用尽或没有该用户）
 说明:
   登录时会在文件中查找用户名并对比密码；最多允许三次尝试
*/
int Login(User* u) {
    User users[MAX_USERS]; // 用于加载用户数据
    int count = 0;         // 实际加载到的用户数
    LoadUsers(users, &count);

    // 如果没有任何用户则需要先注册
    if (count == 0) {
        printf("当前无用户，请先注册。\n");
        Register(u);
        return 1;
    }

    char inputName[20];    // 输入用户名缓冲
    char inputPass[20];    // 输入密码缓冲
    int retry = 3;         // 剩余尝试次数

    while (retry > 0) {
        printf("\n--- 用户登录 (剩余次数:%d) ---\n", retry);
        printf("用户名: ");
        scanf_s("%19s", inputName, (unsigned)_countof(inputName));
        inputName[sizeof(inputName) - 1] = '\0';
        printf("密码: ");
        scanf_s("%19s", inputPass, (unsigned)_countof(inputPass));
        inputPass[sizeof(inputPass) - 1] = '\0';

        int idx = FindUserIndex(users, count, inputName);
        if (idx >= 0 && strcmp(users[idx].password, inputPass) == 0) {
            // 登录成功，返回用户信息
            *u = users[idx];
            printf("登录成功！欢迎 %s 。\n", u->username);
            return 1;
        }
        else {
            printf("账号或密码错误！\n");
            retry--;
        }
    }
    printf("登录失败，尝试次数耗尽。\n");
    return 0;
}

/*
 函数: UpdateUserBestScore
 作用: 在用户完成一次测试后更新其 best_score 并保存到文件（若更优则替换）
 参数:
   u - 指向当前用户（包含 username）， newScore - 本次成绩（时间/分数，数值越小越好或按约定）
 返回:
   0 成功保存或无需更新， -1 保存失败
 说明:
   若 newScore 比 u->best_score 更好（示例按小值为更好），则更新并写回文件
*/
int UpdateUserBestScore(User* u, float newScore) {
    // 载入所有用户，找到匹配用户并更新 best_score
    User users[MAX_USERS];
    int count = 0;
    LoadUsers(users, &count);

    int idx = FindUserIndex(users, count, u->username);
    if (idx < 0) {
        // 用户不存在则尝试追加
        User newUser = *u;
        newUser.best_score = newScore;
        if (SaveSingleUser(&newUser) == 0) {
            *u = newUser;
            return 0;
        }
        return -1;
    }

    // 假设更小的数值代表更优成绩（如果项目以时间为准）
    // 若规则不同，请在调用端按需修改比较逻辑
    if (users[idx].best_score == 0.0f || newScore < users[idx].best_score) {
        users[idx].best_score = newScore;
        // 更新内存副本的 u 值
        u->best_score = newScore;
        if (SaveUsers(users, count) == 0) return 0;
        return -1;
    }
    // 无需更新
    return 0;
}