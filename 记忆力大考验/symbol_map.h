#ifndef SYMBOL_MAP_H
#define SYMBOL_MAP_H

#include <stdbool.h>

typedef struct Game Game;

typedef struct {
    char symbol;          // 符号字母 A-Z
    int position[3][2];   // 该符号在棋盘中的所有位置
    int posCount;         // 该符号在棋盘中的数量
    int matchCount;       // 已匹配成功的组数
    bool inUse;           // 该符号是否在棋盘中存在
} Symbol;

typedef struct {
    Symbol* map;          // 26个字母对应的符号映射表
} SymbolMap;

// 函数声明
// 初始化符号映射表（分配内存并初始化）
void init_symbolmap(SymbolMap* s);

// 清空符号映射表（重置所有数据，不释放内存）
void clear_symbolmap(SymbolMap* s);

// 写入棋盘位置，将棋盘数据录入映射表
void input_symbolmap(SymbolMap* s, Game* g);

// 查找符号
Symbol* find_symbol(SymbolMap* s, char symbol);

// 增加匹配计数（匹配成功时调用）
void increment_matchCount(SymbolMap* s, char symbol);

// 重置所有符号的匹配计数（重新开始时调用）
void reset_matchCount(SymbolMap* s);

// 销毁符号映射表（释放内存）
void destroy_symbolmap(SymbolMap* s);

#endif // SYMBOL_MAP_H