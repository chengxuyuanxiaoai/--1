#ifndef GAME_H_
#define GAME_H_

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include "symbol_map.h"

// 难度级别
typedef enum {
    EASY = 1,    // 4x4, 8种, 每组2个, 显示1.5秒
    MEDIUM,      // 4x5, 10种, 每组2个, 显示1.0秒
    HARD         // 6x6, 12种, 每组3个, 显示0.6秒
} Difficulty;

// 游戏结构体
typedef struct Game{
    int rows;                    // 行数
    int cols;                    // 列数
    int groupSize;               // 每组卡片数量（2或3）
    int symbolTypes;             // 符号种类数
    int totalCells;              // 总格子数
    
    char** board;                // 棋盘数据
    bool** revealed;             // 永久翻开标记
    bool** tempReveal;           // 临时翻开标记
    
    int* tempRows;               // 临时存储选中的行
    int* tempCols;               // 临时存储选中的列
    int tempCount;               // 已选中的数量
    bool waitingForNext;         // 是否在等待后续选择
    
    time_t startTime;            // 开始时间
    int matchedGroups;           // 已匹配组数
    bool gameCompleted;          // 游戏是否完成
    
    SymbolMap symMap;            // 符号映射表
} Game;

// 函数声明
// 获取显示时间（毫秒）
int getDisplayTimeMs(Difficulty diff);

// 获取难度名称
const char* getDifficultyName(Difficulty diff);

// 初始化游戏（根据难度等级）
void init_game(Game* g, Difficulty diff);

// 重置游戏状态
void restart_game(Game* g, Difficulty diff);

// 释放游戏内存
void free_game(Game* g);

// 打印棋盘
void print_board(Game* g);

// 获取用户输入的坐标
int get_coordinate(Game* g, int* row, int* col, const char* prompt);

// 处理猜测逻辑
void process_guess(Game* g, int row, int col, Difficulty diff);

// 运行游戏主循环（返回用时秒数）
float run_game(Game* g, Difficulty diff);

// 清空输入缓冲区
void clear_input(void);

// 检查游戏是否已完成
int is_game_completed(Game* g);

#endif // GAME_H_