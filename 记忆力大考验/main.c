#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "game.h"
#include "user.h"

#ifdef _WIN32
#include <windows.h>
#define SLEEP_MS(ms) Sleep((ms))
#define CLEAR_SCREEN() system("cls")
#else
#include <unistd.h>
#define SLEEP_MS(ms) usleep((ms) * 1000)
#define CLEAR_SCREEN() system("clear")
#endif

// 读取并验证棋盘大小（偶数，2~10）
static int PromptBoardSize(void) {
    int size = 4;
    printf("请输入棋盘大小 N (偶数, 2~10)，回车使用默认 %d: ", size);
    int tmp;
    if (scanf_s("%d", &tmp) == 1) {
        if (tmp >= 2 && tmp <= 10 && tmp % 2 == 0) {
            size = tmp;
        }
        else {
            printf("无效输入，使用默认 %d。\n", size);
        }
    }
    else {
        // 若没有输入整数，清除缓冲并使用默认
        game_clearInputBuffer();
        printf("使用默认 %d。\n", size);
    }
    game_clearInputBuffer();
    return size;
}

int main(void) {
    User currentUser;
    memset(&currentUser, 0, sizeof(currentUser));

    while (1) {
        printf("======== 记忆力大挑战 - 主菜单 ========\n");
        printf("1. 注册\n");
        printf("2. 登录\n");
        printf("3. 退出\n");
        printf("请选择: ");

        int choice = 0;
        if (scanf_s("%d", &choice) != 1) {
            game_clearInputBuffer();
            printf("输入无效。\n\n");
            continue;
        }
        game_clearInputBuffer();

        if (choice == 1) {
            Register(&currentUser);
            printf("\n");
            continue;
        }
        else if (choice == 2) {
            if (!Login(&currentUser)) {
                printf("登录失败。\n\n");
                continue;
            }
            // 登录成功，进入游戏循环
            printf("已登录: %s (best_score = %.2f)\n\n", currentUser.username, currentUser.best_score);

            int boardSize = PromptBoardSize();

            while (1) {
                Game game;
                memset(&game, 0, sizeof(game));
                game_init(&game, boardSize);

                CLEAR_SCREEN();
                printf("\n===== 开始游戏 (大小 %dx%d) =====\n", boardSize, boardSize);
                game_printBoard(&game);

                // 自行控制主循环（不调用 game_run），以便在完成后保存成绩
                while (!game.gameCompleted) {
                    int row, col;
                    if (!game.waitingForSecond) {
                        game_getCoordinate(&game, &row, &col, "请输入第一个坐标 (行 列): ");
                    }
                    else {
                        game_getCoordinate(&game, &row, &col, "请输入第二个坐标 (行 列): ");
                    }
                    game_processGuess(&game, row, col);
                    // 轻微延迟以改善体验
                    SLEEP_MS(200);
                }

                // 游戏完成：计算用时并尝试保存最佳成绩（按时间越小越好）
                time_t endTime = time(NULL);
                double elapsed = difftime(endTime, game.startTime);
                printf("\n本局完成时间: %.2f 秒\n", elapsed);

                // 更新并保存用户最佳成绩
                if (UpdateUserBestScore(&currentUser, (float)elapsed) == 0) {
                    printf("成绩已记录，当前用户最好成绩: %.2f 秒\n", currentUser.best_score);
                }
                else {
                    printf("保存成绩失败。\n");
                }

                // 继续选项： r 再来一局 (相同大小)， n 改大小， q 返回主菜单
                char ch = 0;
                while (1) {
                    printf("\n输入 r 重新开始(相同大小)，n 更改大小，q 返回主菜单: ");
                    if (scanf_s(" %c", &ch, (unsigned)1) != 1) {
                        game_clearInputBuffer();
                        continue;
                    }
                    game_clearInputBuffer();
                    if (ch == 'r' || ch == 'R') {
                        // 重新开始相同大小
                        game_free(&game);
                        break; // 外层 while 会重新创建并开始
                    }
                    else if (ch == 'n' || ch == 'N') {
                        // 更改大小后重新开始
                        game_free(&game);
                        boardSize = PromptBoardSize();
                        break;
                    }
                    else if (ch == 'q' || ch == 'Q') {
                        game_free(&game);
                        goto LOGOUT_TO_MENU;
                    }
                    else {
                        printf("无效输入，请重试。\n");
                    }
                }
            }
        LOGOUT_TO_MENU:
            printf("\n已登出 %s，返回主菜单。\n\n", currentUser.username);
            // 清空当前用户信息（保持为未登录状态）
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