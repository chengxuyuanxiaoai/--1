#ifndef USER_H
#define USER_H

#define ROW 4
#define COL 4
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// 结构体声明
typedef struct {
    char username[20];
    char password[20];
    float best_score; //记录个人最好成绩
} User;
void Register(User* u);
int Login(User* u);
/* 更新并保存用户最佳成绩（若更优则更新） */
int UpdateUserBestScore(User* u, float newScore);

#endif // USER_H