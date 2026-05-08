#ifndef USER_H
#define USER_H

#include <stdio.h>
#include <stdlib.h>

/*
 user.h
 用户账号管理模块头文件
 - 定义 User 结构体（用户名、密码、best_score）
 - 声明注册、登录、成绩更新函数
 - 注意：密码明文存储仅用于练习/课堂项目，生产应使用哈希与加盐
*/

// 结构体声明
typedef struct {
    char username[20];  // 用户名（最多19字符 + 终止符）
    char password[20];  // 密码（最多19字符 + 终止符），示例项目为明文存储
    float best_score[3];   // 用户最好成绩（时间越小越好），0 表示未记录
} User;

/* 函数说明：
 - Register(User* u): 交互式注册新用户，成功后将用户信息保存到文件并把新用户复制到 *u
 - Login(User* u): 交互式登录，成功时将用户信息复制到 *u，返回 1；失败返回 0
 - UpdateUserBestScore(User* u, newScore): 若 newScore 更好则更新文件并返回 0，失败返回 -1
 文件格式：二进制写入 User 结构数组（简单实现）
*/
void Register(User* u);
int Login(User* u);
/* 更新并保存用户最佳成绩（若更优则更新） */
int UpdateUserBestScore(User* u, float newScore, int diffIndex);

#endif // USER_H