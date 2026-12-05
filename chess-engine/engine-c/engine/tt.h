#ifndef TT_H
#define TT_H

#include <stdint.h>

typedef enum {
    EXACT = 0,
    LOWERBOUND = 1,
    UPPERBOUND = 2
} TTFlag;

typedef struct {
    uint64_t hash;
    int32_t score;
    uint16_t move;
    int8_t depth;
    uint8_t flag;
    uint8_t age;
} TTEntry;

void initTT(void);
void ttNewSearch(void);
TTEntry* ttProbe(uint64_t hash);
void ttStore(uint64_t hash, int depth, int score, TTFlag flag, uint16_t move);

#endif
