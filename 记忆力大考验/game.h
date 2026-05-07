// ==================== game.h ====================
#ifndef GAME_H
#define GAME_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>

// 可用的符号集 (支持最多26对，用A-Z)
#define MAX_SYMBOLS 26

// 游戏状态结构体
typedef struct {
    int size;               // 棋盘大小 (size x size)
    int pairCount;          // 符号对数量 = size*size/2
    int* board;             // 一维数组存储符号索引
    bool* matched;          // 是否已配对成功
    bool* tempReveal;       // 临时翻开状态
    int currentRevealCount;
    int firstRow, firstCol;
    int secondRow, secondCol;
    bool waitingForSecond;
    time_t startTime;
    bool gameCompleted;
    int totalPairsMatched;
} Game;

// 函数声明
void game_init(Game* game, int size);
void game_free(Game* game);
void game_shuffle(Game* game);
void game_printBoard(Game* game);
void game_getCoordinate(Game* game, int* row, int* col, const char* prompt);
bool game_isValidCoordinate(Game* game, int row, int col);
void game_processGuess(Game* game, int row, int col);
void game_checkComplete(Game* game);
void game_showResult(Game* game);
void game_run(Game* game);
void game_clearInputBuffer(void);

#endif // GAME_H