#include "symbol_map.h"
#include "game.h"  
#include <stdio.h>
#include <stdlib.h>

void init_symbolmap(SymbolMap* s)
{
    s->map = (Symbol*)malloc(sizeof(Symbol) * 26);
    if (s->map == NULL) {
        printf("内存分配失败\n");
        return;
    }

    for (int i = 0; i < 26; i++) {
        s->map[i].matchCount = 0;
        s->map[i].posCount = 0;
        s->map[i].symbol = 'A' + i;
        s->map[i].inUse = false;

        for (int j = 0; j < 3; j++) {
            s->map[i].position[j][0] = -1;
            s->map[i].position[j][1] = -1;
        }
    }
}

void clear_symbolmap(SymbolMap* s)
{
    if (s == NULL || s->map == NULL) {
        return;
    }
    for (int i = 0; i < 26; i++) {
        s->map[i].matchCount = 0;
        s->map[i].posCount = 0;
        s->map[i].inUse = false;

        for (int j = 0; j < 3; j++) {
            s->map[i].position[j][0] = -1;
            s->map[i].position[j][1] = -1;
        }
    }
}

void input_symbolmap(SymbolMap* s, Game* g)
{
    if (s == NULL || s->map == NULL || g == NULL) {
        return;
    }
    
    // 遍历棋盘，录入每个符号的位置
    for (int i = 0; i < g->rows; i++) {
        for (int j = 0; j < g->cols; j++) {
            char sym = g->board[i][j];
            int index = sym - 'A';  // 计算索引
            
            if (index < 0 || index >= 26) continue;
            
            // 标记该符号被使用
            s->map[index].inUse = true;
            
            // 记录该符号的位置
            int pos = s->map[index].posCount;
            
            // 最多记录3个位置
            if (pos < 3) {
                s->map[index].position[pos][0] = i;
                s->map[index].position[pos][1] = j;
                s->map[index].posCount++;
            }
        }
    }
}

Symbol* find_symbol(SymbolMap* s, char symbol)
{
    if (s == NULL || s->map == NULL) return NULL;
    
    int index = symbol - 'A';
    if (index >= 0 && index < 26 && s->map[index].inUse) {
        return &s->map[index];
    }
    return NULL;
}

void increment_matchCount(SymbolMap* s, char symbol)
{
    Symbol* sym = find_symbol(s, symbol);
    if (sym) {
        sym->matchCount++;
    }
}

void reset_matchCount(SymbolMap* s)
{
    if (s == NULL || s->map == NULL) return;
    
    for (int i = 0; i < 26; i++) {
        if (s->map[i].inUse) {
            s->map[i].matchCount = 0;
        }
    }
}

void destroy_symbolmap(SymbolMap* s)
{
    if (s != NULL && s->map != NULL) {
        free(s->map);
        s->map = NULL;
    }
}