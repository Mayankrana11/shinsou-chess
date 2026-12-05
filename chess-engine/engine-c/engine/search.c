#include "search.h"
#include "eval.h"
#include "ordering.h"
#include "see.h"
#include "tt.h"
#include "../movegen/movegen.h"
#include "../board/board.h"
#include "../utils/constants.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
static double nowMs(void) {
    return emscripten_get_now();
}
#else
#include <time.h>
static double nowMs(void) {
    return (double)clock() * 1000.0 / CLOCKS_PER_SEC;
}
#endif

#define MAX_PLY     64
#define INF         1000000
#define MATE_SCORE  100000
#define MATE_BOUND  (MATE_SCORE - MAX_PLY)
#define HISTORY_MAX 4096

static uint64_t nodes = 0;
static int stopSearch = 0;
static int canStop = 0;
static double startTime = 0.0;
static int timeLimitMs = 0;

static Move rootBest;
static uint16_t rootPrevBest = 0;

static uint64_t hashHistory[HISTORY_MAX];
static int historyCount = 0;

static int lmrTable[64][64];
static int lmrInitialized = 0;

static void initLmrTable(void) {
    if (lmrInitialized) return;
    lmrInitialized = 1;
    for (int d = 0; d < 64; d++) {
        for (int m = 0; m < 64; m++) {
            if (d >= 1 && m >= 1) {
                lmrTable[d][m] = (int)(0.75 + log((double)d) * log((double)m) / 2.25);
            } else {
                lmrTable[d][m] = 0;
            }
        }
    }
}

static inline void checkTime(void) {
    if (canStop && timeLimitMs > 0 && (nowMs() - startTime) >= (double)timeLimitMs) {
        stopSearch = 1;
    }
}

static inline int scoreToTT(int score, int ply) {
    if (score >= MATE_BOUND) return score + ply;
    if (score <= -MATE_BOUND) return score - ply;
    return score;
}

static inline int scoreFromTT(int score, int ply) {
    if (score >= MATE_BOUND) return score - ply;
    if (score <= -MATE_BOUND) return score + ply;
    return score;
}

static inline int hasNonPawnMaterial(const Position* pos, int side) {
    uint64_t sidePieces = (side == WHITE) ? pos->whitePieces : pos->blackPieces;
    return ((pos->knights | pos->bishops | pos->rooks | pos->queens) & sidePieces) != 0;
}

/* ========================================================
 *  History / Repetition
 * ======================================================== */

void searchClearHistory(void) {
    historyCount = 0;
}

void searchPushHistory(uint64_t hash) {
    if (historyCount < HISTORY_MAX - MAX_PLY - 8) {
        hashHistory[historyCount++] = hash;
    }
}

int searchIsRepetition(const Position* pos) {
    int limit = historyCount - pos->halfmoveClock;
    if (limit < 0) limit = 0;
    for (int i = historyCount - 2; i >= limit; i -= 2) {
        if (hashHistory[i] == pos->hash) return 1;
    }
    return 0;
}

/* ========================================================
 *  Perft — move generation correctness testing
 * ======================================================== */

uint64_t perft(Position* pos, int depth) {
    if (depth == 0) return 1;
    Move moves[MAX_MOVES];
    int moveCount = generateLegalMoves(pos, moves);
    uint64_t count = 0;
    for (int i = 0; i < moveCount; i++) {
        makeMove(pos, &moves[i]);
        count += perft(pos, depth - 1);
        undoMove(pos, &moves[i]);
    }
    return count;
}

void perftDivide(Position* pos, int depth) {
    if (depth == 0) return;
    Move moves[MAX_MOVES];
    int moveCount = generateLegalMoves(pos, moves);
    uint64_t totalNodes = 0;
    for (int i = 0; i < moveCount; i++) {
        makeMove(pos, &moves[i]);
        uint64_t count = perft(pos, depth - 1);
        undoMove(pos, &moves[i]);
        printf("%c%c%c%c: %llu\n",
               'a' + moves[i].fromCol, '8' - moves[i].fromRow,
               'a' + moves[i].toCol, '8' - moves[i].toRow,
               (unsigned long long)count);
        totalNodes += count;
    }
    printf("\nTotal nodes: %llu\n", (unsigned long long)totalNodes);
}

/* ========================================================
 *  Quiescence Search
 * ======================================================== */

static int quiesce(Position* pos, int alpha, int beta, int ply) {
    if (stopSearch) return 0;
    nodes++;
    if ((nodes & 2047) == 0) {
        checkTime();
        if (stopSearch) return 0;
    }

    int stm = pos->sideToMove;
    if (ply >= MAX_PLY - 1) {
        return evaluate(pos) * stm;
    }

    int inCheck = isInCheck(pos, stm);
    int standPat = 0;
    int bestScore;
    Move moves[MAX_MOVES];
    int n;

    if (inCheck) {
        bestScore = -INF;
        n = generatePseudoLegalMoves(pos, moves);
        scoreCaptures(moves, n);
    } else {
        standPat = evaluate(pos) * stm;
        if (standPat >= beta) return standPat;
        if (standPat > alpha) alpha = standPat;
        bestScore = standPat;
        n = generateCaptures(pos, moves);
        scoreCaptures(moves, n);
    }

    int legal = 0;
    for (int i = 0; i < n; i++) {
        pickBestMove(moves, n, i);
        Move* m = &moves[i];

        if (!inCheck) {
            if (m->type == MOVE_PROMOTION) {
                int p = m->promotion < 0 ? -m->promotion : m->promotion;
                if (p != WQUEEN) continue;
            }
            if (m->type != MOVE_PROMOTION &&
                standPat + getPieceValue(m->captured) + 200 <= alpha) {
                continue;
            }
            if (m->type == MOVE_NORMAL && see(pos, m) < 0) {
                continue;
            }
        }

        makeMove(pos, m);
        if (isInCheck(pos, stm)) {
            undoMove(pos, m);
            continue;
        }
        legal++;

        int score = -quiesce(pos, -beta, -alpha, ply + 1);
        undoMove(pos, m);

        if (stopSearch) return 0;

        if (score > bestScore) {
            bestScore = score;
            if (score > alpha) {
                alpha = score;
                if (score >= beta) break;
            }
        }
    }

    if (inCheck && legal == 0) {
        return -MATE_SCORE + ply;
    }

    return bestScore;
}

/* ========================================================
 *  Negamax Alpha-Beta Search with PVS, NMP, RFP, LMR, LMP
 * ======================================================== */

static int negamax(Position* pos, int depth, int alpha, int beta, int ply, int doNull) {
    int pvNode = (beta - alpha > 1);
    int rootNode = (ply == 0);

    if (stopSearch) return 0;
    nodes++;
    if ((nodes & 2047) == 0) {
        checkTime();
        if (stopSearch) return 0;
    }

    int stm = pos->sideToMove;

    if (!rootNode) {
        if (pos->halfmoveClock >= 100 || searchIsRepetition(pos)) {
            return 0;
        }
        if (ply >= MAX_PLY - 1) {
            return evaluate(pos) * stm;
        }

        /* Mate distance pruning */
        int mateAlpha = -MATE_SCORE + ply;
        int mateBeta = MATE_SCORE - ply - 1;
        if (mateAlpha > alpha) alpha = mateAlpha;
        if (mateBeta < beta) beta = mateBeta;
        if (alpha >= beta) return alpha;
    }

    int inCheck = isInCheck(pos, stm);
    if (inCheck) depth++; /* Check extension */

    if (depth <= 0) {
        return quiesce(pos, alpha, beta, ply);
    }

    int alphaOrig = alpha;
    TTEntry* tte = ttProbe(pos->hash);
    uint16_t ttMove = tte ? tte->move : 0;

    if (tte && !pvNode && tte->depth >= depth) {
        int s = scoreFromTT(tte->score, ply);
        if (tte->flag == EXACT) return s;
        if (tte->flag == LOWERBOUND && s >= beta) return s;
        if (tte->flag == UPPERBOUND && s <= alpha) return s;
    }

    if (rootNode && rootPrevBest) {
        ttMove = rootPrevBest;
    }

    int staticEval = inCheck ? -INF : (evaluate(pos) * stm);

    if (!pvNode && !inCheck && beta < MATE_BOUND && beta > -MATE_BOUND) {
        /* Reverse Futility Pruning */
        if (depth <= 6 && staticEval - 100 * depth >= beta) {
            return staticEval;
        }

        /* Null Move Pruning */
        if (doNull && depth >= 3 && staticEval >= beta && hasNonPawnMaterial(pos, stm)) {
            int R = 3 + depth / 4;
            Position nullPos = *pos;
            nullPos.sideToMove = -stm;
            nullPos.hash ^= side_key;
            if (nullPos.enPassantCol != -1) {
                nullPos.hash ^= ep_keys[nullPos.enPassantCol];
            }
            nullPos.enPassantRow = -1;
            nullPos.enPassantCol = -1;
            nullPos.halfmoveClock = 0;

            int pushed = 0;
            if (historyCount < HISTORY_MAX) {
                hashHistory[historyCount++] = pos->hash;
                pushed = 1;
            }
            int s = -negamax(&nullPos, depth - 1 - R, -beta, -beta + 1, ply + 1, 0);
            if (pushed) historyCount--;

            if (stopSearch) return 0;
            if (s >= beta) {
                return (s >= MATE_BOUND) ? beta : s;
            }
        }
    }

    Move moves[MAX_MOVES];
    int n = generatePseudoLegalMoves(pos, moves);
    scoreMoves(moves, n, ply, stm);

    for (int i = 0; i < n; i++) {
        if (ttMove && packMove(&moves[i]) == ttMove) {
            moves[i].score = TT_MOVE_SCORE;
        } else if (moves[i].captured != EMPTY && moves[i].type == MOVE_NORMAL && see(pos, &moves[i]) < 0) {
            moves[i].score = BAD_CAPTURE_SCORE + (moves[i].score - CAPTURE_SCORE_BASE);
        }
    }

    int legalMoves = 0;
    int bestScore = -INF;
    uint16_t bestPacked = 0;

    for (int i = 0; i < n; i++) {
        pickBestMove(moves, n, i);
        Move* m = &moves[i];
        int isQuiet = (m->captured == EMPTY && m->type != MOVE_PROMOTION);

        makeMove(pos, m);
        if (isInCheck(pos, stm)) {
            undoMove(pos, m);
            continue;
        }
        legalMoves++;
        int givesCheck = isInCheck(pos, -stm);

        if (!rootNode && !pvNode && !inCheck && isQuiet && !givesCheck &&
            legalMoves > 1 && bestScore > -MATE_BOUND) {
            /* Late Move Pruning */
            if (depth <= 3 && legalMoves > 3 + depth * depth) {
                undoMove(pos, m);
                continue;
            }
            /* Futility Pruning */
            if (depth <= 3 && staticEval + 100 + 100 * depth <= alpha) {
                undoMove(pos, m);
                continue;
            }
        }

        int pushed = 0;
        if (historyCount < HISTORY_MAX) {
            hashHistory[historyCount++] = m->prevHash;
            pushed = 1;
        }

        int newDepth = depth - 1;
        int score;

        if (legalMoves == 1) {
            score = -negamax(pos, newDepth, -beta, -alpha, ply + 1, 1);
        } else {
            int R = 0;
            if (depth >= 3 && isQuiet && !inCheck && !givesCheck && legalMoves > 3) {
                int dIdx = depth < 63 ? depth : 63;
                int mIdx = legalMoves < 63 ? legalMoves : 63;
                R = lmrTable[dIdx][mIdx];
                if (pvNode) R--;
                if (m->score >= KILLER_SCORE_2) R--;
                if (R < 0) R = 0;
                if (R > newDepth - 1) R = newDepth - 1;
            }

            score = -negamax(pos, newDepth - R, -alpha - 1, -alpha, ply + 1, 1);
            if (!stopSearch && score > alpha && R > 0) {
                score = -negamax(pos, newDepth, -alpha - 1, -alpha, ply + 1, 1);
            }
            if (!stopSearch && score > alpha && score < beta) {
                score = -negamax(pos, newDepth, -beta, -alpha, ply + 1, 1);
            }
        }

        if (pushed) historyCount--;
        undoMove(pos, m);

        if (stopSearch) return 0;

        if (score > bestScore) {
            bestScore = score;
            bestPacked = packMove(m);
            if (rootNode) {
                rootBest = *m;
            }
            if (score > alpha) {
                alpha = score;
                if (score >= beta) {
                    if (isQuiet) {
                        updateKillers(m, ply);
                        updateHistory(m, stm, depth);
                    }
                    break;
                }
            }
        }
    }

    if (legalMoves == 0) {
        return inCheck ? (-MATE_SCORE + ply) : 0;
    }

    TTFlag flag = (bestScore >= beta) ? LOWERBOUND : ((bestScore > alphaOrig) ? EXACT : UPPERBOUND);
    ttStore(pos->hash, depth, scoreToTT(bestScore, ply), flag, bestPacked);

    return bestScore;
}

/* ========================================================
 *  Search Entry Points
 * ======================================================== */

int searchPosition(Position* pos, const SearchLimits* limits, SearchResult* result) {
    initLmrTable();
    if (pos->allPieces == 0) {
        syncBitboards(pos);
    }

    nodes = 0;
    stopSearch = 0;
    canStop = 0;
    startTime = nowMs();
    timeLimitMs = limits ? limits->timeLimitMs : 0;
    ttNewSearch();
    initOrdering();
    rootPrevBest = 0;

    int maxDepth = limits ? limits->maxDepth : 6;
    if (maxDepth < 1) maxDepth = 1;
    if (maxDepth > MAX_PLY - 2) maxDepth = MAX_PLY - 2;

    Move legal[MAX_MOVES];
    int n = generateLegalMoves(pos, legal);
    if (n == 0) {
        int s = isInCheck(pos, pos->sideToMove) ? -MATE_SCORE : 0;
        if (result) {
            memset(&result->bestMove, 0, sizeof(Move));
            result->bestMove.fromRow = -1;
            result->score = s;
            result->depth = 0;
            result->nodes = 0;
            result->timeMs = nowMs() - startTime;
        }
        return s;
    }

    Move best = legal[0];
    int bestScore = 0;
    int prevScore = 0;
    int completed = 0;

    for (int d = 1; d <= maxDepth; d++) {
        int window = 40;
        int alpha = -INF;
        int beta = INF;
        if (d >= 4) {
            alpha = prevScore - window;
            beta = prevScore + window;
        }

        int score = 0;
        for (;;) {
            rootBest = best;
            score = negamax(pos, d, alpha, beta, 0, 1);
            if (stopSearch) break;

            if (score <= alpha) {
                alpha = alpha - window;
                if (alpha < -INF) alpha = -INF;
                window *= 2;
            } else if (score >= beta) {
                beta = beta + window;
                if (beta > INF) beta = INF;
                window *= 2;
            } else {
                break;
            }

            if (window > 1000) {
                alpha = -INF;
                beta = INF;
            }
        }

        if (stopSearch) break;

        best = rootBest;
        bestScore = score;
        prevScore = score;
        completed = d;
        rootPrevBest = packMove(&best);
        canStop = 1;

        if (n == 1) break;
        if (timeLimitMs > 0 && (nowMs() - startTime) > (double)timeLimitMs * 0.5) break;

        int absScore = score < 0 ? -score : score;
        if (absScore >= MATE_BOUND && completed >= 2 && (MATE_SCORE - absScore) <= d) break;
    }

    if (result) {
        result->bestMove = best;
        result->score = bestScore;
        result->depth = completed;
        result->nodes = nodes;
        result->timeMs = nowMs() - startTime;
    }

    return bestScore;
}

int findBestMove(Position* pos, int depth, Move* bestMove) {
    SearchLimits limits;
    limits.maxDepth = depth;
    limits.timeLimitMs = 0;
    SearchResult res;
    int score = searchPosition(pos, &limits, &res);
    if (bestMove) *bestMove = res.bestMove;
    return score;
}
