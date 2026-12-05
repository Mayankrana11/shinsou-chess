#ifndef SEARCH_H
#define SEARCH_H

#include "../utils/types.h"
#include <stdint.h>

typedef struct {
    int maxDepth;
    int timeLimitMs; /* 0 = no time limit */
} SearchLimits;

typedef struct {
    Move bestMove;
    int score;
    int depth;
    uint64_t nodes;
    double timeMs;
} SearchResult;

/* Perft utilities */
uint64_t perft(Position* pos, int depth);
void perftDivide(Position* pos, int depth);

/* Search entry points */
int searchPosition(Position* pos, const SearchLimits* limits, SearchResult* result);
int findBestMove(Position* pos, int depth, Move* bestMove);

/* Game history & repetition detection */
void searchClearHistory(void);
void searchPushHistory(uint64_t hash);
int searchIsRepetition(const Position* pos);

#endif
