#include "tt.h"
#include <string.h>

#define TT_SIZE (1 << 20)
static TTEntry tt[TT_SIZE];
static uint8_t ttAge = 0;

void initTT(void) {
    memset(tt, 0, sizeof(tt));
    ttAge = 0;
}

void ttNewSearch(void) {
    ttAge++;
}

TTEntry* ttProbe(uint64_t hash) {
    TTEntry* e = &tt[hash & (TT_SIZE - 1)];
    if (e->hash == hash) {
        return e;
    }
    return NULL;
}

void ttStore(uint64_t hash, int depth, int score, TTFlag flag, uint16_t move) {
    TTEntry* e = &tt[hash & (TT_SIZE - 1)];

    if (e->hash == 0 || e->age != ttAge || depth >= e->depth || (e->hash == hash && flag == EXACT)) {
        uint16_t keepMove = (e->hash == hash && move == 0) ? e->move : move;
        e->hash = hash;
        e->score = (int32_t)score;
        e->move = keepMove;
        e->depth = (int8_t)depth;
        e->flag = (uint8_t)flag;
        e->age = ttAge;
    }
}
