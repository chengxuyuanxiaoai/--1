/*
user.c
用户管理模块实现（详细注释版）
功能：
 - 用户注册/登录
 - 持久化用户信息到二进制文件 "users.dat"
 - 每个用户保存三个难度的最好成绩 best_score[3]（索引：0=EASY,1=MEDIUM,2=HARD）
 - 更新指定难度的最好成绩并生成对应难度的 Top5 排行榜文本文件（ranking_easy.txt 等）

重要说明：
 - 为了简单，用户以二进制数组形式整体读写（LoadUsers / SaveUsers）。
 - 由于 User 结构体在磁盘上的二进制格式发生变化，替换本文件后请删除或备份已有的 users.dat。
 - 密码以明文保存仅用于课堂练习，生产环境必须使用哈希+salt。
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "user.h"

#define USERS_FILENAME "users.dat"    // 用户数据文件（二进制）
#define MAX_USERS 100                 // 最大用户数（内存缓冲上限）

/* ---------- 内部静态函数声明（仅在本文件使用） ---------- */
/* 从 USERS_FILENAME 加载所有用户记录到 users[]，返回 0 成功，-1 文件打开失败（count=0） */
static int LoadUsers(User users[], int* count);
/* 覆盖写入 users[0..count-1] 到 USERS_FILENAME，返回 0 成功，-1 失败 */
static int SaveUsers(const User users[], int count);
/* 根据用户名在 users[] 中查索引，未找到返回 -1 */
static int FindUserIndex(const User users[], int count, const char* name);
/* 简单密码安全性检测，返回等级：0/1/2/3（详见实现） */
static int PasswordStrength(const char* pwd);
/* 将单个用户追加或更新到 users.dat（内存加载、修改、覆盖写回），返回 0 成功，-1 失败 */
static int SaveSingleUser(const User* u);
/* 生成并保存指定难度的 Top5 排行文本文件（只对有成绩的用户排序） */
static void SaveLeaderboard(int diffIndex, const User users[], int count);


/* ---------------- 实现：LoadUsers ----------------
   作用: 从二进制文件读取所有 User 记录
   参数:
     users - 输出数组（外部分配），接收读取到的用户
     count - 输出参数，返回实际读取到的数量
   返回:
     0 成功，-1 文件无法打开（但 *count 被设为 0）
   说明:
     - 以结构体 sizeof(User) 为单位读取，注意不同编译器或结构体变化会导致兼容性问题
*/
static int LoadUsers(User users[], int* count) {
    FILE* fp = fopen(USERS_FILENAME, "rb");
    if (!fp) {
        *count = 0;
        return -1;
    }

    int idx = 0;
    while (idx < MAX_USERS && fread(&users[idx], sizeof(User), 1, fp) == 1) {
        idx++;
    }
    *count = idx;
    fclose(fp);
    return 0;
}


/* ---------------- 实现：SaveUsers ----------------
   作用: 将 users[0..count-1] 覆盖写入 users.dat
   返回: 0 成功，-1 失败
   说明: 简单实现，不做文件锁和原子替换；可在生产中改为写临时文件后重命名以保证原子性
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


/* ---------------- 实现：FindUserIndex ----------------
   作用: 在 users 数组中查找 username 的索引（精确匹配）
   返回: >=0 找到的索引；-1 未找到
*/
static int FindUserIndex(const User users[], int count, const char* name) {
    for (int i = 0; i < count; ++i) {
        if (strcmp(users[i].username, name) == 0) return i;
    }
    return -1;
}


/* ---------------- 实现：PasswordStrength ----------------
   作用: 检测密码强度，满足作业要求的分级（示例）
   规则:
     - 长度 < 6 -> 返回 0（不安全）
     - 仅 1 类字符 -> 返回 1（不安全）
     - 2 类字符 -> 返回 2（中度）
     - >=3 类字符 -> 返回 3（安全）
   字符类别按：数字、大写字母、小写字母、其它符号
*/
static int PasswordStrength(const char* pwd) {
    int len = (int)strlen(pwd);
    if (len < 6) return 0;

    int hasDigit = 0, hasLower = 0, hasUpper = 0, hasOther = 0;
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
    return 3;
}


/* ---------------- 实现：SaveSingleUser ----------------
   作用: 将单个用户写入文件（若存在则更新，否则追加）
   实现策略（简单）：
     1. 载入所有用户到内存数组
     2. 查找同名用户并更新或追加
     3. 覆盖写回整个用户数组到文件
   返回：0 成功，-1 失败（磁盘写入或满额）
*/
static int SaveSingleUser(const User* u) {
    User users[MAX_USERS];
    int count = 0;
    LoadUsers(users, &count);

    int idx = FindUserIndex(users, count, u->username);
    if (idx >= 0) {
        users[idx] = *u;
    }
    else {
        if (count >= MAX_USERS) return -1;
        users[count++] = *u;
    }
    return SaveUsers(users, count);
}


/* ---------------- 导出函数：Register ----------------
   交互式注册（控制台）
   参数:
     u - 输出参数，注册成功时将新用户信息复制到 *u
   行为:
     - 要求输入用户名、密码
     - 检查用户名是否重复
     - 检测密码强度并给出提示（不强制拒绝）
     - 初始化 best_score[3] = {0,0,0}
     - 将用户保存到 users.dat（覆盖写回全部用户）
*/
void Register(User* u) {
    User users[MAX_USERS];
    int count = 0;
    LoadUsers(users, &count);

    char usernameBuf[20];
    char passwordBuf[20];

    while (1) {
        printf("--- 用户注册 ---\n");
        printf("请输入用户名 (不超过19个字符): ");
        scanf_s("%19s", usernameBuf, (unsigned)sizeof(usernameBuf));
        usernameBuf[sizeof(usernameBuf) - 1] = '\0';

        if (FindUserIndex(users, count, usernameBuf) != -1) {
            printf("该用户名已存在，请更换用户名。\n");
            continue;
        }

        printf("请输入密码 (不超过19个字符): ");
        scanf_s("%19s", passwordBuf, (unsigned)sizeof(passwordBuf));
        passwordBuf[sizeof(passwordBuf) - 1] = '\0';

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

        User newUser;
        memset(&newUser, 0, sizeof(newUser));
        strcpy_s(newUser.username, sizeof(newUser.username), usernameBuf);
        strcpy_s(newUser.password, sizeof(newUser.password), passwordBuf);
        newUser.best_score[0] = newUser.best_score[1] = newUser.best_score[2] = 0.0f;

        if (SaveSingleUser(&newUser) == 0) {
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


/* ---------------- 导出函数：Login ----------------
   交互式登录（控制台）
   参数:
     u - 输出参数，登录成功时将用户信息复制到 *u
   返回:
     1 登录成功（*u 已填充）
     0 登录失败
   说明:
     - 最多允许三次尝试
     - 若无用户则提示注册并调用 Register
*/
int Login(User* u) {
    User users[MAX_USERS];
    int count = 0;
    LoadUsers(users, &count);

    if (count == 0) {
        printf("当前无用户，请先注册。\n");
        Register(u);
        return 1;
    }

    char inputName[20];
    char inputPass[20];
    int retry = 3;

    while (retry > 0) {
        printf("\n--- 用户登录 (剩余次数:%d) ---\n", retry);
        printf("用户名: ");
        scanf_s("%19s", inputName, (unsigned)sizeof(inputName));
        inputName[sizeof(inputName) - 1] = '\0';
        printf("密码: ");
        scanf_s("%19s", inputPass, (unsigned)sizeof(inputPass));
        inputPass[sizeof(inputPass) - 1] = '\0';

        int idx = FindUserIndex(users, count, inputName);
        if (idx >= 0 && strcmp(users[idx].password, inputPass) == 0) {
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


/* ---------------- 导出函数：UpdateUserBestScore ----------------
   作用: 更新指定用户在 diffIndex 难度上的最好成绩（若 newScore 更优）
   参数:
     u        - 指向当前用户（包含 username）
     newScore - 本次成绩（时间/分数，越小越好）
     diffIndex- 难度索引：0=EASY,1=MEDIUM,2=HARD
   返回:
     0 成功（或无需更新）， -1 保存失败
   行为:
     - 载入所有用户，找到匹配用户名并比较 diffIndex 成绩
     - 若原成绩为 0 或 newScore 更小则更新并写回文件
     - 同时触发更新该难度的排行榜文本文件
*/
int UpdateUserBestScore(User* u, float newScore, int diffIndex) {
    if (diffIndex < 0 || diffIndex > 2) return -1;

    User users[MAX_USERS];
    int count = 0;
    LoadUsers(users, &count);

    int idx = FindUserIndex(users, count, u->username);
    if (idx < 0) {
        // 用户不存在则追加并设置该难度成绩
        User newUser = *u;
        newUser.best_score[0] = newUser.best_score[1] = newUser.best_score[2] = 0.0f;
        newUser.best_score[diffIndex] = newScore;
        if (SaveSingleUser(&newUser) == 0) {
            *u = newUser;
            LoadUsers(users, &count);
            SaveLeaderboard(diffIndex, users, count);
            return 0;
        }
        return -1;
    }

    float existing = users[idx].best_score[diffIndex];
    if (existing == 0.0f || newScore < existing) {
        users[idx].best_score[diffIndex] = newScore;
        u->best_score[diffIndex] = newScore;
        if (SaveUsers(users, count) == 0) {
            SaveLeaderboard(diffIndex, users, count);
            return 0;
        }
        return -1;
    }
    // 无需更新
    return 0;
}


/* ---------------- 实现：SaveLeaderboard ----------------
   作用: 为指定难度生成文本排行榜文件（ranking_easy.txt / ranking_medium.txt / ranking_hard.txt）
   行为:
     - 收集所有 users 中在该难度有成绩 (>0) 的项
     - 升序排序（时间小优先），取前 5 写入文本文件，每行格式："排名. 用户名 分数"
   说明:
     - 简单实现：内存排序，性能对 MAX_USERS=100 足够
     - 文本文件便于检查与展示
*/
static void SaveLeaderboard(int diffIndex, const User users[], int count) {
    if (diffIndex < 0 || diffIndex > 2) return;
    const char* names[3] = { "easy", "medium", "hard" };
    char fname[64];
    sprintf_s(fname, sizeof(fname), "ranking_%s.txt", names[diffIndex]);

    int idxs[MAX_USERS];
    int candidates = 0;
    for (int i = 0; i < count; ++i) {
        float s = users[i].best_score[diffIndex];
        if (s > 0.0f) {
            idxs[candidates++] = i;
        }
    }

    if (candidates == 0) {
        // 写空文件（或删除旧文件），这里简化为写空文件
        FILE* fp = fopen(fname, "w");
        if (fp) fclose(fp);
        return;
    }

    // 简单选择/冒泡排序索引（升序）
    for (int i = 0; i < candidates - 1; ++i) {
        for (int j = i + 1; j < candidates; ++j) {
            if (users[idxs[j]].best_score[diffIndex] < users[idxs[i]].best_score[diffIndex]) {
                int tmp = idxs[i]; idxs[i] = idxs[j]; idxs[j] = tmp;
            }
        }
    }

    FILE* fp = fopen(fname, "w");
    if (!fp) return;
    int top = candidates < 5 ? candidates : 5;
    for (int i = 0; i < top; ++i) {
        int id = idxs[i];
        fprintf(fp, "%d. %s %.2f\n", i + 1, users[id].username, users[id].best_score[diffIndex]);
    }
    fclose(fp);
}