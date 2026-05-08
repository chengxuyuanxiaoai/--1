#include "game.h"
#include "symbol_map.h"

#ifdef _WIN32
    #include <windows.h>
    #define SLEEP_MS(ms) Sleep(ms)
    #define CLEAR_SCREEN() system("cls")
#else
    #include <unistd.h>
    #define SLEEP_MS(ms) usleep((ms) * 1000)
    #define CLEAR_SCREEN() system("clear")
#endif

// 定义符号 A-Z
static const char SYMBOLS[] = {'A','B','C','D','E','F','G','H','I','J','K','L','M',
'N','O','P','Q','R','S','T','U','V','W','X','Y','Z'};

int getDisplayTimeMs(Difficulty diff) {
    switch (diff) {
        case EASY:   return 1500;   // 简单模式1.5秒
        case MEDIUM: return 1000;   // 中等模式1.0秒
        case HARD:   return 600;    // 困难模式0.6秒
        default:     return 1000;
    }
}

const char* getDifficultyName(Difficulty diff) {
    switch (diff) {
        case EASY:   return "简单 (4x4)";
        case MEDIUM: return "中等 (4x5)";
        case HARD:   return "困难 (6x6)";
        default:     return "未知";
    }
}

void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int is_game_completed(Game* g) {
    return g->gameCompleted;
}


void init_game(Game* g, Difficulty diff) {
    //根据难度设置参数
    switch (diff) {
        case EASY:
            g->rows = 4;
            g->cols = 4;
            g->groupSize = 2;
            g->symbolTypes = 8;
            break;
        case MEDIUM:
            g->rows = 4;
            g->cols = 5;
            g->groupSize = 2;
            g->symbolTypes = 10;
            break;
        case HARD:
            g->rows = 6;
            g->cols = 6;
            g->groupSize = 3;
            g->symbolTypes = 12;
            break;
        default:
            g->rows = 4;
            g->cols = 4;
            g->groupSize = 2;
            g->symbolTypes = 8;
            break;
    }
    
    g->totalCells = g->rows * g->cols;
    g->matchedGroups = 0;
    g->tempCount = 0;
    g->waitingForNext = false;
    g->gameCompleted = false;
    
    //动态分配内存
    g->board = (char**)malloc(g->rows * sizeof(char*));
    g->revealed = (bool**)malloc(g->rows * sizeof(bool*));
    g->tempReveal = (bool**)malloc(g->rows * sizeof(bool*));
    for (int i = 0; i < g->rows; i++) {
        g->board[i] = (char*)malloc(g->cols * sizeof(char));
        g->revealed[i] = (bool*)calloc(g->cols, sizeof(bool));
        g->tempReveal[i] = (bool*)calloc(g->cols, sizeof(bool));
    }
    
    //临时存储猜的位置
    g->tempRows = (int*)malloc(g->groupSize * sizeof(int));
    g->tempCols = (int*)malloc(g->groupSize * sizeof(int));
    
    //初始化符号映射表
    init_symbolmap(&g->symMap);
    
    //生成符号池
    int totalSymbols = g->symbolTypes * g->groupSize;
    char* symbolsPool = (char*)malloc(totalSymbols * sizeof(char));
    int idx = 0;
    for (int i = 0; i < g->symbolTypes; i++) {
        for (int j = 0; j < g->groupSize; j++) {
            symbolsPool[idx++] = SYMBOLS[i];
        }
    }
    
    //随机打乱
    srand((unsigned int)time(NULL));
    for (int i = totalSymbols - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        char temp = symbolsPool[i];
        symbolsPool[i] = symbolsPool[j];
        symbolsPool[j] = temp;
    }
    
    //填入棋盘
    idx = 0;
    for (int i = 0; i < g->rows; i++) {
        for (int j = 0; j < g->cols; j++) {
            g->board[i][j] = symbolsPool[idx++];
        }
    }
    
    free(symbolsPool);
    
    //将棋盘数据录入符号映射表
    clear_symbolmap(&g->symMap);
    input_symbolmap(&g->symMap, g);
    
    g->startTime = time(NULL);
}


void restart_game(Game* g, Difficulty diff) {
    // 重置符号映射表的匹配计数
    reset_matchCount(&g->symMap);
    
    // 重置游戏状态
    g->matchedGroups = 0;
    g->tempCount = 0;
    g->waitingForNext = false;
    g->gameCompleted = false;
    
    // 重置 revealed 和 tempReveal
    for (int i = 0; i < g->rows; i++) {
        for (int j = 0; j < g->cols; j++) {
            g->revealed[i][j] = false;
            g->tempReveal[i][j] = false;
        }
    }
    
    g->startTime = time(NULL);
}


void free_game(Game* g) {
    for (int i = 0; i < g->rows; i++) {
        free(g->board[i]);
        free(g->revealed[i]);
        free(g->tempReveal[i]);
    }
    free(g->board);
    free(g->revealed);
    free(g->tempReveal);
    free(g->tempRows);
    free(g->tempCols);
    
    destroy_symbolmap(&g->symMap);
}


void print_board(Game* g) {
    printf("\n    ");
    for (int col = 0; col < g->cols; col++) {
        printf(" %2d ", col);
    }
    printf("\n    ");
    for (int col = 0; col < g->cols; col++) {
        printf("----");
    }
    printf("\n");
    
    for (int i = 0; i < g->rows; i++) {
        printf(" %2d |", i);
        for (int j = 0; j < g->cols; j++) {
            if (g->revealed[i][j]) {
                printf(" %c  ", g->board[i][j]);
            } else if (g->tempReveal[i][j]) {
                printf(" %c  ", g->board[i][j]);
            } else {
                printf(" ?  ");
            }
        }
        printf("\n");
    }
    printf("\n已匹配: %d / %d 组 (每组%d个)\n", 
           g->matchedGroups, g->symbolTypes, g->groupSize);
}


int get_coordinate(Game* g, int* row, int* col, const char* prompt) {
    int r, c;
    printf("%s", prompt);
    
    if (scanf_s("%d %d", &r, &c) != 2) {
        clear_input();
        printf("输入无效，请输入两个整数\n");
        return 0;
    }
    clear_input();
    
    if (r < 0 || r >= g->rows || c < 0 || c >= g->cols) {
        printf("坐标超出范围，请输入0~%d 0~%d\n", g->rows - 1, g->cols - 1);
        return 0;
    }
    
    if (g->revealed[r][c]) {
        printf("这个位置已经翻开过了\n");
        return 0;
    }
    if (g->tempReveal[r][c]) {
        printf("这个位置在当前组中已选过\n");
        return 0;
    }
    
    *row = r;
    *col = c;
    return 1;
}


void process_guess(Game* g, int row, int col, Difficulty diff) {
    if (!g->waitingForNext) {
        // 清空临时显示
        for (int i = 0; i < g->rows; i++) {
            for (int j = 0; j < g->cols; j++) {
                g->tempReveal[i][j] = false;
            }
        }
        g->tempCount = 0;
        
        g->tempRows[g->tempCount] = row;
        g->tempCols[g->tempCount] = col;
        g->tempCount++;
        g->tempReveal[row][col] = true;
        g->waitingForNext = true;
        
        printf("\n已选择第1个位置 (%d,%d)\n", row, col);
        print_board(g);
    } else {
        // 检查是否重复选择同一个位置
        for (int i = 0; i < g->tempCount; i++) {
            if (g->tempRows[i] == row && g->tempCols[i] == col) {
                printf("不能重复选择同一个位置\n");
                return;
            }
        }
        
        g->tempRows[g->tempCount] = row;
        g->tempCols[g->tempCount] = col;
        g->tempCount++;
        g->tempReveal[row][col] = true;
        
        printf("\n已选择第%d个位置 (%d,%d)\n", g->tempCount, row, col);
        print_board(g);
        
        // 检查是否已选满 groupSize 个位置
        if (g->tempCount == g->groupSize) {
            // 检查这些位置的字符是否相同
            char targetSymbol = g->board[g->tempRows[0]][g->tempCols[0]];
            int allMatch = 1;
            
            for (int i = 1; i < g->tempCount; i++) {
                if (g->board[g->tempRows[i]][g->tempCols[i]] != targetSymbol) {
                    allMatch = 0;
                    break;
                }
            }
            
            if (allMatch) {
                // 匹配成功，永久翻开
                for (int i = 0; i < g->tempCount; i++) {
                    int r = g->tempRows[i];
                    int c = g->tempCols[i];
                    g->revealed[r][c] = true;
                    g->tempReveal[r][c] = false;
                }
                g->matchedGroups++;
                increment_matchCount(&g->symMap, targetSymbol);
                
                printf("\n? 匹配成功 '%c' ！\n", targetSymbol);
                g->waitingForNext = false;
                print_board(g);
            } else {
                // 匹配失败，显示后翻转回去
                printf("\n? 匹配失败 %.1f秒后继续...\n", getDisplayTimeMs(diff) / 1000.0);
                print_board(g);
                SLEEP_MS(getDisplayTimeMs(diff));
                
                for (int i = 0; i < g->tempCount; i++) {
                    int r = g->tempRows[i];
                    int c = g->tempCols[i];
                    g->tempReveal[r][c] = false;
                }
                g->waitingForNext = false;
                CLEAR_SCREEN();
                printf("\n===== 继续游戏 =====\n");
                print_board(g);
            }
        }
    }
}


float run_game(Game* g, Difficulty diff) {
    CLEAR_SCREEN();
    printf("========================================\n");
    printf("       记忆力大挑战 - %s\n", getDifficultyName(diff));
    printf("========================================\n");
    printf("棋盘: %d x %d | 每组: %d个 | 共%d种符号\n", 
           g->rows, g->cols, g->groupSize, g->symbolTypes);
    printf("显示时间: %.1f秒\n", getDisplayTimeMs(diff) / 1000.0);
    printf("========================================\n\n");
    
    print_board(g);
    
    while (!g->gameCompleted) {
        int row, col;
        
        if (!g->waitingForNext) {
            printf("\n>>> 请选择第一张卡片 <<<\n");
            while (!get_coordinate(g, &row, &col, "请输入第1个位置 (行 列): "));
            process_guess(g, row, col, diff);
        } else {
            char prompt[50];
            sprintf_s(prompt,sizeof(prompt), "请输入第%d个位置 (行 列): ", g->tempCount + 1);
            while (!get_coordinate(g, &row, &col, prompt));
            process_guess(g, row, col, diff);
        }
        
        // 检查是否通关
        if (g->matchedGroups == g->symbolTypes) {
            g->gameCompleted = true;
            float elapsed = (float)difftime(time(NULL), g->startTime);
            printf("\n========================================\n");
            printf("   恭喜通关！\n");
            printf("   用时: %.2f 秒\n", elapsed);
            printf("========================================\n");
            return elapsed;
        }
        
        SLEEP_MS(100);
    }
    
    return 0;
}