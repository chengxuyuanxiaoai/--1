/*
main.c
主程序（详细注释版）
功能与说明：
 - 程序主菜单：注册 / 登录 / 退出
 - 登录后选择难度（简单 / 中等 / 困难）并开始游戏回合
 - 游戏完成后调用 UpdateUserBestScore(&currentUser, elapsed, diffIndex) 按难度保存成绩
 - 支持重来 (r)、改难度 (n)、登出 (q)
 - 修复并统一了 scanf_s / sprintf_s 的安全用法（为 %c 提供长度，为 sprintf_s 提供缓冲大小）
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "user.h"

/* 打印主菜单 */
static void print_main_menu(void) {
    printf("======== 记忆力大挑战 - 主菜单 ========\n");
    printf("1. 注册\n");
    printf("2. 登录\n");
    printf("3. 退出\n");
    printf("请选择: ");
}

/* 打印难度菜单 */
static void print_difficulty_menu(void) {
    printf("\n选择难度:\n");
    printf("1. 简单 (4x4)\n");
    printf("2. 中等 (4x5)\n");
    printf("3. 困难 (6x6)\n");
    printf("请选择 (默认 1): ");
}

int main(void) {
    User currentUser;
    memset(&currentUser, 0, sizeof(currentUser));

    while (1) {
        print_main_menu();

        int choice = 0;
        if (scanf_s("%d", &choice) != 1) {
            clear_input();
            printf("输入无效。\n\n");
            continue;
        }
        clear_input();

        if (choice == 1) {
            /* 注册流程 */
            Register(&currentUser);
            printf("\n");
            continue;
        }
        else if (choice == 2) {
            /* 登录流程 */
            if (!Login(&currentUser)) {
                printf("登录失败。\n\n");
                continue;
            }

            /* 登录成功后显示用户在三个难度上的最好成绩（未记录以 0.00 显示） */
            printf("已登录: %s (best: 简单 %.2f, 中等 %.2f, 困难 %.2f)\n\n",
                currentUser.username,
                currentUser.best_score[0],
                currentUser.best_score[1],
                currentUser.best_score[2]);

            /* 选择难度 */
            int diffChoice = 0;
            print_difficulty_menu();
            if (scanf_s("%d", &diffChoice) != 1) {
                clear_input();
                diffChoice = 1;
                printf("使用默认难度: 简单\n");
            }
            clear_input();

            Difficulty diff = EASY;
            if (diffChoice == 2) diff = MEDIUM;
            else if (diffChoice == 3) diff = HARD;

            /* 会话循环：用户可以重复玩（r）、更改难度（n）、登出返回主菜单（q） */
            while (1) {
                Game g;
                memset(&g, 0, sizeof(g));
                init_game(&g, diff);

                /* 运行游戏并获取用时（秒） */
                float elapsed = run_game(&g, diff);

                if (elapsed > 0.0f) {
                    printf("\n本局完成时间: %.2f 秒\n", elapsed);
                    /* diff 枚举值从 1 开始，映射到索引 0..2 */
                    int diffIndex = (int)diff - 1;
                    if (UpdateUserBestScore(&currentUser, elapsed, diffIndex) == 0) {
                        printf("成绩已记录，当前用户该难度最好成绩: %.2f 秒\n", currentUser.best_score[diffIndex]);
                    }
                    else {
                        printf("保存成绩失败。\n");
                    }
                }

                /* 释放本局资源 */
                free_game(&g);

                /* 局后选项循环：r/n/q */
                char ch = 0;
                while (1) {
                    printf("\n输入 r 重新开始(相同难度)，n 更改难度，q 返回主菜单: ");
                    /* 对 %c 使用 scanf_s 时须提供 buffer size 参数（MSVC 要求） */
                    if (scanf_s(" %c", &ch, (unsigned)1) != 1) {
                        clear_input();
                        continue;
                    }
                    clear_input();

                    if (ch == 'r' || ch == 'R') {
                        /* 重新开始：外层 while 会重新创建 Game */
                        break;
                    }
                    else if (ch == 'n' || ch == 'N') {
                        /* 更改难度并重新开始 */
                        print_difficulty_menu();
                        if (scanf_s("%d", &diffChoice) != 1) {
                            clear_input();
                            diffChoice = 1;
                        }
                        clear_input();
                        if (diffChoice == 1) diff = EASY;
                        else if (diffChoice == 2) diff = MEDIUM;
                        else if (diffChoice == 3) diff = HARD;
                        break;
                    }
                    else if (ch == 'q' || ch == 'Q') {
                        /* 登出并返回主菜单 */
                        goto LOGOUT_TO_MENU;
                    }
                    else {
                        printf("无效输入，请重试。\n");
                    }
                } // end 局后选项循环
            } // end 会话 while

        LOGOUT_TO_MENU:
            printf("\n已登出 %s，返回主菜单。\n\n", currentUser.username);
            memset(&currentUser, 0, sizeof(currentUser));
            continue;
        }
        else if (choice == 3) {
            printf("退出程序，再见。\n");
            return 0;
        }
        else {
            printf("无效选择。\n\n");
        }
    }

    return 0;
}