// ==================== game.c ====================
#include "game.h"

#ifdef _WIN32
    #include <windows.h>
    #define SLEEP_SEC(sec) Sleep((sec) * 1000)
    #define CLEAR_SCREEN() system("cls")
#else
    #include <unistd.h>
    #define SLEEP_SEC(sec) sleep(sec)
    #define CLEAR_SCREEN() system("clear")
#endif

// 全局符号表
static const char SYMBOLS[] = {'A','B','C','D','E','F','G','H','I','J','K','L','M',
                                'N','O','P','Q','R','S','T','U','V','W','X','Y','Z'};

// 获取一维索引
static int getIndex(Game* game, int row, int col) {
    return row * game->size + col;
}

// 设置布尔数组的值
static void setBool(Game* game, int row, int col, bool* arr, bool value) {
    arr[getIndex(game, row, col)] = value;
}

// 获取布尔数组的值
static bool getBool(Game* game, int row, int col, bool* arr) {
    return arr[getIndex(game, row, col)];
}

// 初始化游戏
void game_init(Game* game, int size) {
    game->size = size;
    game->pairCount = (size * size) / 2;
    
    int totalCells = size * size;
    game->board = (int*)malloc(totalCells * sizeof(int));
    game->matched = (bool*)malloc(totalCells * sizeof(bool));
    game->tempReveal = (bool*)malloc(totalCells * sizeof(bool));
    
    if (!game->board || !game->matched || !game->tempReveal) {
        printf("内存分配失败！\n");
        exit(1);
    }
    
    // 符号索引数组: 每个符号出现两次
    int* symbolsArray = (int*)malloc(totalCells * sizeof(int));
    for (int i = 0; i < game->pairCount; i++) {
        symbolsArray[2 * i] = i % MAX_SYMBOLS;
        symbolsArray[2 * i + 1] = i % MAX_SYMBOLS;
    }
    
    // 随机打乱数组
    srand((unsigned int)time(NULL));
    for (int i = totalCells - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = symbolsArray[i];
        symbolsArray[i] = symbolsArray[j];
        symbolsArray[j] = temp;
    }
    
    // 填入board
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            int idx = getIndex(game, i, j);
            game->board[idx] = symbolsArray[idx];
            setBool(game, i, j, game->matched, false);
            setBool(game, i, j, game->tempReveal, false);
        }
    }
    
    free(symbolsArray);
    
    game->currentRevealCount = 0;
    game->waitingForSecond = false;
    game->gameCompleted = false;
    game->totalPairsMatched = 0;
    game->firstRow = game->firstCol = -1;
    game->secondRow = game->secondCol = -1;
    game->startTime = time(NULL);
}

// 释放内存
void game_free(Game* game) {
    free(game->board);
    free(game->matched);
    free(game->tempReveal);
}

// 重置游戏
void game_shuffle(Game* game) {
    int oldSize = game->size;
    game_free(game);
    game_init(game, oldSize);
}

// 显示面板
void game_printBoard(Game* game) {
    printf("\n  ");
    for (int col = 0; col < game->size; col++) {
        printf("  %d  ", col);
    }
    printf("\n");
    for (int i = 0; i < game->size; i++) {
        printf("%d ", i);
        for (int j = 0; j < game->size; j++) {
            if (getBool(game, i, j, game->matched)) {
                printf("  %c  ", SYMBOLS[game->board[getIndex(game, i, j)] % MAX_SYMBOLS]);
            } 
            else if (getBool(game, i, j, game->tempReveal)) {
                printf("  %c  ", SYMBOLS[game->board[getIndex(game, i, j)] % MAX_SYMBOLS]);
            }
            else {
                printf("  ?  ");
            }
        }
        printf("\n\n");
    }
    printf("\n提示: 输入坐标格式 [行 列]，例如: 0 2\n");
    printf("已配对: %d / %d 对\n", game->totalPairsMatched, game->pairCount);
}

// 清除输入缓冲区
void game_clearInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// 坐标合法性检查
bool game_isValidCoordinate(Game* game, int row, int col) {
    return (row >= 0 && row < game->size && col >= 0 && col < game->size);
}

// 获取玩家输入的坐标
void game_getCoordinate(Game* game, int* row, int* col, const char* prompt) {
    int r, c;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d %d", &r, &c) == 2) {
            if (game_isValidCoordinate(game, r, c)) {
                if (getBool(game, r, c, game->matched)) {
                    printf("这个位置的符号已经配对成功！不能重复选择。请重新输入。\n");
                    continue;
                }
                if (game->waitingForSecond && getBool(game, r, c, game->tempReveal)) {
                    printf("这张牌已经翻开等待匹配，不能重复选择同一张。请重新输入。\n");
                    continue;
                }
                *row = r;
                *col = c;
                break;
            } else {
                printf("无效坐标，请输入0~%d之间的整数。\n", game->size - 1);
            }
        } else {
            printf("输入无效，请以空格分隔行和列，例如: 1 2\n");
            game_clearInputBuffer();
        }
    }
    game_clearInputBuffer();
}

// 检查游戏是否完成
void game_checkComplete(Game* game) {
    if (game->totalPairsMatched == game->pairCount) {
        game->gameCompleted = true;
        time_t endTime = time(NULL);
        double elapsed = difftime(endTime, game->startTime);
        printf("\n恭喜！你完成了所有配对！\n");
        printf("完成时间: %.2f 秒\n", elapsed);
    }
}

// 显示游戏结果并询问是否继续
void game_showResult(Game* game) {
    time_t endTime = time(NULL);
    double elapsed = difftime(endTime, game->startTime);
    printf("\n======== 成绩记录 ========\n");
    printf("   棋盘大小: %d x %d\n", game->size, game->size);
    printf("   配对完成时间: %.2f 秒\n", elapsed);
    printf("   匹配对数: %d / %d\n", game->totalPairsMatched, game->pairCount);
    printf("==========================\n");
    printf("输入 r 重新开始游戏(同样大小)，输入 n 重新设置棋盘大小，输入 q 退出: ");
    char choice;
    scanf(" %c", &choice);
    game_clearInputBuffer();
    if (choice == 'r' || choice == 'R') {
        int oldSize = game->size;
        game_free(game);
        game_init(game, oldSize);
        game->gameCompleted = false;
        game->waitingForSecond = false;
        game->currentRevealCount = 0;
        CLEAR_SCREEN();
        printf("\n======== 新的一局 ========\n");
        game_printBoard(game);
    } else if (choice == 'n' || choice == 'N') {
        int newSize;
        printf("请输入新的棋盘大小 N (偶数, 2~10): ");
        while (1) {
            if (scanf("%d", &newSize) == 1) {
                if (newSize >= 2 && newSize <= 10 && newSize % 2 == 0) {
                    break;
                } else {
                    printf("请输入偶数且范围在2~10之间的数字: ");
                }
            } else {
                printf("输入无效，请输入整数: ");
                game_clearInputBuffer();
            }
        }
        game_clearInputBuffer();
        game_free(game);
        game_init(game, newSize);
        game->gameCompleted = false;
        game->waitingForSecond = false;
        game->currentRevealCount = 0;
        CLEAR_SCREEN();
        printf("\n======== 新的一局 (大小 %dx%d) ========\n", game->size, game->size);
        game_printBoard(game);
    } else {
        printf("感谢游玩，再见！\n");
        game_free(game);
        exit(0);
    }
}

// 主要猜测逻辑
void game_processGuess(Game* game, int row, int col) {
    if (!game->waitingForSecond) {
        game->firstRow = row;
        game->firstCol = col;
        setBool(game, game->firstRow, game->firstCol, game->tempReveal, true);
        game->currentRevealCount = 1;
        game->waitingForSecond = true;
        printf("\n-> 已翻开 (%d,%d)，请选择第二个位置:\n", game->firstRow, game->firstCol);
        game_printBoard(game);
    } 
    else {
        game->secondRow = row;
        game->secondCol = col;
        if (game->firstRow == game->secondRow && game->firstCol == game->secondCol) {
            printf("不能选择同一个位置！请重新选择第二个位置。\n");
            return;
        }
        setBool(game, game->secondRow, game->secondCol, game->tempReveal, true);
        game->currentRevealCount = 2;
        printf("\n-> 已翻开 (%d,%d)，检查配对中...\n", game->secondRow, game->secondCol);
        game_printBoard(game);
        
        int idx1 = getIndex(game, game->firstRow, game->firstCol);
        int idx2 = getIndex(game, game->secondRow, game->secondCol);
        bool isMatch = (game->board[idx1] == game->board[idx2]);
        
        if (isMatch) {
            setBool(game, game->firstRow, game->firstCol, game->matched, true);
            setBool(game, game->secondRow, game->secondCol, game->matched, true);
            setBool(game, game->firstRow, game->firstCol, game->tempReveal, false);
            setBool(game, game->secondRow, game->secondCol, game->tempReveal, false);
            game->totalPairsMatched++;
            printf("\n[正确] 配对正确！符号 '%c' 永久显示。\n", SYMBOLS[game->board[idx1] % MAX_SYMBOLS]);
            game->currentRevealCount = 0;
            game->waitingForSecond = false;
            game_printBoard(game);
            game_checkComplete(game);
        } 
        else {
            printf("\n[错误] 配对错误！ (%d,%d) 是 '%c' , (%d,%d) 是 '%c' ，1秒后关闭...\n",
                   game->firstRow, game->firstCol, SYMBOLS[game->board[idx1] % MAX_SYMBOLS],
                   game->secondRow, game->secondCol, SYMBOLS[game->board[idx2] % MAX_SYMBOLS]);
            SLEEP_SEC(1);
            setBool(game, game->firstRow, game->firstCol, game->tempReveal, false);
            setBool(game, game->secondRow, game->secondCol, game->tempReveal, false);
            game->currentRevealCount = 0;
            game->waitingForSecond = false;
            CLEAR_SCREEN();
            printf("\n===== 记忆力大挑战 =====\n");
            game_printBoard(game);
        }
    }
}

// 游戏主循环
void game_run(Game* game) {
    CLEAR_SCREEN();
    printf("**************************************************\n");
    printf("       记忆力大挑战\n");
    printf("   规则：%dx%d 网格中有 %d 对不同的符号。\n", game->size, game->size, game->pairCount);
    printf("   每次输入两个坐标（行和列），尝试配对相同的符号。\n");
    printf("   - 配对正确：符号会永久显示。\n");
    printf("   - 配对错误：两张牌会显示1秒后重新盖牌。\n");
    printf("   目标：用最短时间配对所有符号。\n");
    printf("**************************************************\n\n");
    game_printBoard(game);
    
    while (!game->gameCompleted) {
        int row, col;
        if (!game->waitingForSecond) {
            game_getCoordinate(game, &row, &col, "请输入第一个坐标 (行 列): ");
        } else {
            game_getCoordinate(game, &row, &col, "请输入第二个坐标 (行 列): ");
        }
        game_processGuess(game, row, col);
        if (game->gameCompleted) {
            game_showResult(game);
            break;
        }
#ifdef _WIN32
        Sleep(200);
#else
        usleep(200000);
#endif
    }
}