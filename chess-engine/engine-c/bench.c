#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "board/board.h"
#include "board/notation.h"
#include "fen/fen.h"
#include "engine/search.h"
#include "engine/ordering.h"
#include "engine/tt.h"
#include "utils/constants.h"

typedef struct {
    const char* name;
    const char* fen;
} BenchPos;

typedef struct {
    const char* name;
    const char* fen;
    const char* best;
} WacPos;

static const BenchPos PART_A[] = {
    { "startpos",   "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" },
    { "kiwipete",   "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1" },
    { "italian",    "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4" },
    { "middlegame", "r2q1rk1/ppp2ppp/2np1n2/2b1p1B1/2B1P1b1/2NP1N2/PPP2PPP/R2Q1RK1 w - - 0 8" },
    { "pos3",       "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1" },
    { "endgame",    "6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1" }
};

static const WacPos PART_B[] = {
    { "WAC.001", "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - 0 1", "g3g6" },
    { "WAC.002", "8/7p/5k2/5p2/p1p2P2/Pr1pPK2/1P1R3P/8 b - - 0 1",             "b3b2" },
    { "WAC.003", "5rk1/1ppb3p/p1pb4/6q1/3P1p1r/2P1R2P/PP1BQ1P1/5RKR b - - 0 1", "h4g4" },
    { "WAC.004", "r1bq2rk/pp3pbp/2p1p1pQ/7P/3P4/2PB1N2/PP3PPR/2KR4 w - - 0 1",  "h6h7" },
    { "WAC.005", "5k2/6pp/p1qN4/1p1p4/3P4/2PKP2Q/PP3r2/3R4 b - - 0 1",          "c6c4" },
    { "WAC.006", "7k/p7/1R5K/6r1/6p1/6P1/8/8 w - - 0 1",                        "b6b7" },
    { "WAC.007", "rnbqkb1r/pppp1ppp/8/4P3/6n1/7P/PPPNPPP1/R1BQKBNR b KQkq - 0 1", "g4e3" },
    { "WAC.008", "r4q1k/p2bR1rp/2p2Q1N/5p2/5p2/2P5/PP3PPP/R5K1 w - - 0 1",      "e7f7" },
    { "WAC.009", "3q1rk1/p4pp1/2pb3p/3p4/6Pr/1PNQ4/P1PB1PP1/4RRK1 b - - 0 1",   "d6h2" },
    { "WAC.010", "2br2k1/2q3rn/p2NppQ1/2p1P3/Pp5R/4P3/1P3PPP/3R2K1 w - - 0 1",  "h4h7" }
};

int main(int argc, char** argv) {
    int depth = 6;
    if (argc > 1) {
        int d = atoi(argv[1]);
        if (d > 0) depth = d;
    }

    initZobrist();
    initTT();

    printf("=== Part A: Fixed-Depth Benchmark (depth=%d) ===\n", depth);
    double totalMsA = 0.0;
    int numA = (int)(sizeof(PART_A) / sizeof(PART_A[0]));
    for (int i = 0; i < numA; i++) {
        Position pos;
        parseFEN(&pos, PART_A[i].fen);
        initTT();
        initOrdering();
        searchClearHistory();

        Move best = {0};
        clock_t t0 = clock();
        int score = findBestMove(&pos, depth, &best);
        clock_t t1 = clock();

        double ms = (double)(t1 - t0) * 1000.0 / CLOCKS_PER_SEC;
        totalMsA += ms;
        char uci[6];
        moveToUCI(&best, uci);
        printf("  %-12s  best=%-5s  score=%7d  time=%8.1f ms\n",
               PART_A[i].name, uci, score, ms);
    }
    printf("Part A total time: %.1f ms\n\n", totalMsA);

    printf("=== Part B: WAC Tactics (depth=%d) ===\n", depth);
    int solved = 0;
    double totalMsB = 0.0;
    int numB = (int)(sizeof(PART_B) / sizeof(PART_B[0]));
    for (int i = 0; i < numB; i++) {
        Position pos;
        parseFEN(&pos, PART_B[i].fen);
        initTT();
        initOrdering();
        searchClearHistory();

        Move best = {0};
        clock_t t0 = clock();
        int score = findBestMove(&pos, depth, &best);
        clock_t t1 = clock();

        double ms = (double)(t1 - t0) * 1000.0 / CLOCKS_PER_SEC;
        totalMsB += ms;
        char uci[6];
        moveToUCI(&best, uci);
        int ok = (strcmp(uci, PART_B[i].best) == 0);
        if (ok) solved++;
        printf("  %-8s  expected=%-5s  got=%-5s  [%s]  score=%7d  time=%8.1f ms\n",
               PART_B[i].name, PART_B[i].best, uci, ok ? "SOLVED" : "MISS  ", score, ms);
    }
    printf("Part B solved: %d/%d  total time: %.1f ms\n\n", solved, numB, totalMsB);

    printf("=== Part C: Time-Limited Search (1000 ms) ===\n");
    uint64_t totalNodesC = 0;
    double totalMsC = 0.0;
    for (int i = 0; i < numA; i++) {
        Position pos;
        parseFEN(&pos, PART_A[i].fen);
        initTT();
        initOrdering();
        searchClearHistory();

        SearchLimits lim = { 64, 1000 };
        SearchResult res;
        searchPosition(&pos, &lim, &res);

        char uci[6];
        moveToUCI(&res.bestMove, uci);
        double nps = (res.timeMs > 0.0) ? ((double)res.nodes * 1000.0 / res.timeMs) : 0.0;
        totalNodesC += res.nodes;
        totalMsC += res.timeMs;
        printf("  %-12s  best=%-5s  depth=%2d  score=%7d  nodes=%9llu  time=%6.1f ms  nps=%9.0f\n",
               PART_A[i].name, uci, res.depth, res.score,
               (unsigned long long)res.nodes, res.timeMs, nps);
    }
    double avgNps = (totalMsC > 0.0) ? ((double)totalNodesC * 1000.0 / totalMsC) : 0.0;
    printf("Part C aggregate NPS: %.0f  (nodes=%llu, time=%.1f ms)\n\n",
           avgNps, (unsigned long long)totalNodesC, totalMsC);

    printf("=== Part D: WAC Tactics (Time-Limited 1000 ms) ===\n");
    int solvedD = 0;
    double totalMsD = 0.0;
    for (int i = 0; i < numB; i++) {
        Position pos;
        parseFEN(&pos, PART_B[i].fen);
        initTT();
        initOrdering();
        searchClearHistory();

        SearchLimits lim = { 64, 1000 };
        SearchResult res;
        searchPosition(&pos, &lim, &res);

        char uci[6];
        moveToUCI(&res.bestMove, uci);
        int ok = (strcmp(uci, PART_B[i].best) == 0);
        if (ok) solvedD++;
        totalMsD += res.timeMs;
        printf("  %-8s  expected=%-5s  got=%-5s  [%s]  depth=%2d  score=%7d  time=%6.1f ms\n",
               PART_B[i].name, PART_B[i].best, uci, ok ? "SOLVED" : "MISS  ",
               res.depth, res.score, res.timeMs);
    }
    printf("Part D solved: %d/%d  total time: %.1f ms\n", solvedD, numB, totalMsD);

    return 0;
}
