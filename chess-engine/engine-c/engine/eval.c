#include "eval.h"
#include "../movegen/attacks.h"
#include "../utils/bitboard.h"
#include "../utils/constants.h"
#include <stdlib.h>

/* Simple piece values for SEE / delta pruning / non-pawn material */
#define PAWN_VALUE   100
#define KNIGHT_VALUE 320
#define BISHOP_VALUE 330
#define ROOK_VALUE   500
#define QUEEN_VALUE  900

#define FILE_A 0x0101010101010101ULL
#define FILE_H 0x8080808080808080ULL

/* PeSTO Tapered Evaluation values & PSTs (a8..h1 order, index 0 = a8) */
static const int mgVal[7] = { 0, 82, 337, 365, 477, 1025, 0 };
static const int egVal[7] = { 0, 94, 281, 297, 512,  936, 0 };

static const int mg_pawn[64] = {
      0,   0,   0,   0,   0,   0,  0,   0,
     98, 134,  61,  95,  68, 126, 34, -11,
     -6,   7,  26,  31,  65,  56, 25, -20,
    -14,  13,   6,  21,  23,  12, 17, -23,
    -27,  -2,  -5,  12,  17,   6, 10, -25,
    -26,  -4,  -4, -10,   3,   3, 33, -12,
    -35,  -1, -20, -23, -15,  24, 38, -22,
      0,   0,   0,   0,   0,   0,  0,   0
};

static const int eg_pawn[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
     94, 100,  85,  67,  56,  53,  82,  84,
     32,  24,  13,   5,  -2,   4,  17,  17,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
      4,   7,  -6,   1,   0,  -5,  -1,  -8,
     13,   8,   8,  10,  13,   0,   2,  -7,
      0,   0,   0,   0,   0,   0,   0,   0
};

static const int mg_knight[64] = {
    -167, -89, -34, -49,  61, -97, -15, -107,
     -73, -41,  72,  36,  23,  62,   7,  -17,
     -47,  60,  37,  65,  84, 129,  73,   44,
      -9,  17,  19,  53,  37,  69,  18,   22,
     -13,   4,  16,  13,  28,  19,  21,   -8,
     -23,  -9,  12,  10,  19,  17,  25,  -16,
     -29, -53, -12,  -3,  -1,  18, -14,  -19,
    -105, -21, -58, -33, -17, -28, -19,  -23
};

static const int eg_knight[64] = {
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64
};

static const int mg_bishop[64] = {
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
     -4,   5,  19,  50,  37,  37,   7,  -2,
     -6,  13,  13,  26,  34,  12,  10,   4,
      0,  15,  15,  15,  14,  27,  18,  10,
      4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21
};

static const int eg_bishop[64] = {
    -14, -21, -11,  -8, -7,  -9, -17, -24,
     -8,  -4,   7, -12, -3, -13,  -4, -14,
      2,  -8,   0,  -1, -2,   6,   0,   4,
     -3,   9,  12,   9, 14,  10,   3,   2,
     -6,   3,  13,  19,  7,  10,  -3,  -9,
    -12,  -3,   8,  10, 13,   3,  -7, -15,
    -14, -18,  -7,  -1,  4,  -9, -15, -27,
    -23,  -9, -23,  -5, -9, -16,  -5, -17
};

static const int mg_rook[64] = {
     32,  42,  32,  51, 63,  9,  31,  43,
     27,  32,  58,  62, 80, 67,  26,  44,
     -5,  19,  26,  36, 17, 45,  61,  16,
    -24, -11,   7,  26, 24, 35,  -8, -20,
    -36, -26, -12,  -1,  9, -7,   6, -23,
    -45, -25, -16, -17,  3,  0,  -5, -33,
    -44, -16, -20,  -9, -1, 11,  -6, -71,
    -19, -13,   1,  17, 16,  7, -37, -26
};

static const int eg_rook[64] = {
    13, 10, 18, 15, 12,  12,   8,   5,
    11, 13, 13, 11, -3,   3,   8,   3,
     7,  7,  7,  5,  4,  -3,  -5,  -3,
     4,  3, 13,  1,  2,   1,  -1,   2,
     3,  5,  8,  4, -5,  -6,  -8, -11,
    -4,  0, -5, -1, -7, -12,  -8, -16,
    -6, -6,  0,  2, -9,  -9, -11,  -3,
    -9,  2,  3, -1, -5, -13,   4, -20
};

static const int mg_queen[64] = {
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
     -1, -18,  -9,  10, -15, -25, -31, -50
};

static const int eg_queen[64] = {
     -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
      3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41
};

static const int mg_king[64] = {
    -65,  23,  16, -15, -56, -34,   2,  13,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
     -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14
};

static const int eg_king[64] = {
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
     10,  17,  23,  15,  20,  45,  44,  13,
     -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43
};

static const int passedMg[8] = { 0, 0,  5, 10, 20, 35, 55, 0 };
static const int passedEg[8] = { 0, 5, 10, 20, 35, 60, 90, 0 };

static uint64_t fileBB[8];
static uint64_t adjFilesBB[8];
static uint64_t passedBB[2][64];
static int evalMasksInitialized = 0;

static void initEvalMasks(void) {
    if (evalMasksInitialized) return;
    evalMasksInitialized = 1;

    for (int f = 0; f < 8; f++) {
        fileBB[f] = FILE_A << f;
    }
    for (int f = 0; f < 8; f++) {
        uint64_t adj = 0;
        if (f > 0) adj |= fileBB[f - 1];
        if (f < 7) adj |= fileBB[f + 1];
        adjFilesBB[f] = adj;
    }
    for (int sq = 0; sq < 64; sq++) {
        int r = sq / 8;
        int f = sq % 8;
        uint64_t span = fileBB[f] | adjFilesBB[f];

        /* White: ranks strictly above r */
        if (r < 7) {
            uint64_t ahead = ~0ULL << ((r + 1) * 8);
            passedBB[0][sq] = span & ahead;
        } else {
            passedBB[0][sq] = 0;
        }

        /* Black: ranks strictly below r */
        if (r > 0) {
            uint64_t ahead = (1ULL << (r * 8)) - 1ULL;
            passedBB[1][sq] = span & ahead;
        } else {
            passedBB[1][sq] = 0;
        }
    }
}

static inline int pstIndex(int sq, int colorIdx) {
    int row = index_to_row(sq);
    int col = index_to_col(sq);
    return (colorIdx == 0) ? (row * 8 + col) : ((7 - row) * 8 + col);
}

static inline int centerDist(int sq) {
    int r = sq / 8;
    int f = sq % 8;
    int dr = (3 - r > r - 4) ? (3 - r) : (r - 4);
    int df = (3 - f > f - 4) ? (3 - f) : (f - 4);
    return dr + df;
}

static inline int manhattanDist(int sq1, int sq2) {
    int dr = (sq1 / 8) - (sq2 / 8);
    int df = (sq1 % 8) - (sq2 % 8);
    if (dr < 0) dr = -dr;
    if (df < 0) df = -df;
    return dr + df;
}

int getPieceValue(int piece) {
    int type = piece > 0 ? piece : -piece;
    switch (type) {
        case WPAWN:   return PAWN_VALUE;
        case WKNIGHT: return KNIGHT_VALUE;
        case WBISHOP: return BISHOP_VALUE;
        case WROOK:   return ROOK_VALUE;
        case WQUEEN:  return QUEEN_VALUE;
        case WKING:   return 0;
        default:      return 0;
    }
}

int evaluate(Position* pos) {
    if (pos->allPieces == 0) {
        syncBitboards(pos);
    }
    initEvalMasks();

    uint64_t colorBB[2] = { pos->whitePieces, pos->blackPieces };
    uint64_t pawnsByColor[2] = { pos->pawns & pos->whitePieces, pos->pawns & pos->blackPieces };
    uint64_t allPawns = pos->pawns;

    uint64_t pawnAtt[2];
    pawnAtt[0] = ((pawnsByColor[0] << 7) & ~FILE_H) | ((pawnsByColor[0] << 9) & ~FILE_A);
    pawnAtt[1] = ((pawnsByColor[1] >> 7) & ~FILE_A) | ((pawnsByColor[1] >> 9) & ~FILE_H);

    int hasKing[2] = { 0, 0 };
    int ksq[2] = { -1, -1 };
    uint64_t kingZone[2] = { 0, 0 };

    for (int c = 0; c < 2; c++) {
        uint64_t kbb = pos->kings & colorBB[c];
        if (kbb) {
            hasKing[c] = 1;
            ksq[c] = lsb(kbb);
            kingZone[c] = king_attacks[ksq[c]] | (1ULL << ksq[c]);
        }
    }

    int mgScore[2] = { 0, 0 };
    int egScore[2] = { 0, 0 };
    int npm[2] = { 0, 0 };
    int kingAttackUnits[2] = { 0, 0 };
    int phase = 0;

    for (int c = 0; c < 2; c++) {
        int enemy = 1 - c;
        uint64_t own = colorBB[c];
        uint64_t ownPawns = pawnsByColor[c];
        uint64_t enemyPawns = pawnsByColor[enemy];
        uint64_t mobSafe = ~own & ~pawnAtt[enemy];

        /* 1. Pawns */
        uint64_t bb = ownPawns;
        while (bb) {
            int sq = lsb(bb);
            bb &= bb - 1ULL;
            int idx = pstIndex(sq, c);
            mgScore[c] += mgVal[1] + mg_pawn[idx];
            egScore[c] += egVal[1] + eg_pawn[idx];

            /* Passed pawn */
            if (!(passedBB[c][sq] & enemyPawns)) {
                int relRank = (c == 0) ? (sq / 8) : (7 - (sq / 8));
                mgScore[c] += passedMg[relRank];
                egScore[c] += passedEg[relRank];
            }

            /* Isolated pawn */
            if (!(adjFilesBB[sq % 8] & ownPawns)) {
                mgScore[c] -= 10;
                egScore[c] -= 15;
            }
        }

        /* Doubled pawns */
        for (int f = 0; f < 8; f++) {
            int cnt = pop_count(ownPawns & fileBB[f]);
            if (cnt > 1) {
                mgScore[c] -= (cnt - 1) * 10;
                egScore[c] -= (cnt - 1) * 20;
            }
        }

        /* 2. Knights */
        bb = pos->knights & own;
        while (bb) {
            int sq = lsb(bb);
            bb &= bb - 1ULL;
            int idx = pstIndex(sq, c);
            mgScore[c] += mgVal[2] + mg_knight[idx];
            egScore[c] += egVal[2] + eg_knight[idx];
            phase += 1;
            npm[c] += KNIGHT_VALUE;

            uint64_t att = knight_attacks[sq];
            int mob = pop_count(att & mobSafe);
            mgScore[c] += (mob - 4) * 4;
            egScore[c] += (mob - 4) * 4;

            if (hasKing[enemy]) {
                kingAttackUnits[enemy] += pop_count(att & kingZone[enemy]) * 2;
            }
        }

        /* 3. Bishops */
        int bishopCount = 0;
        bb = pos->bishops & own;
        while (bb) {
            int sq = lsb(bb);
            bb &= bb - 1ULL;
            int idx = pstIndex(sq, c);
            mgScore[c] += mgVal[3] + mg_bishop[idx];
            egScore[c] += egVal[3] + eg_bishop[idx];
            phase += 1;
            npm[c] += BISHOP_VALUE;
            bishopCount++;

            uint64_t att = get_bishop_attacks(sq, pos->allPieces);
            int mob = pop_count(att & mobSafe);
            mgScore[c] += (mob - 6) * 5;
            egScore[c] += (mob - 6) * 5;

            if (hasKing[enemy]) {
                kingAttackUnits[enemy] += pop_count(att & kingZone[enemy]) * 2;
            }
        }
        if (bishopCount >= 2) {
            mgScore[c] += 30;
            egScore[c] += 50;
        }

        /* 4. Rooks */
        bb = pos->rooks & own;
        while (bb) {
            int sq = lsb(bb);
            bb &= bb - 1ULL;
            int idx = pstIndex(sq, c);
            mgScore[c] += mgVal[4] + mg_rook[idx];
            egScore[c] += egVal[4] + eg_rook[idx];
            phase += 2;
            npm[c] += ROOK_VALUE;

            uint64_t att = get_rook_attacks(sq, pos->allPieces);
            int mob = pop_count(att & mobSafe);
            mgScore[c] += (mob - 7) * 2;
            egScore[c] += (mob - 7) * 4;

            int f = sq % 8;
            if (!(allPawns & fileBB[f])) {
                mgScore[c] += 25;
                egScore[c] += 10;
            } else if (!(ownPawns & fileBB[f])) {
                mgScore[c] += 12;
                egScore[c] += 5;
            }

            if (hasKing[enemy]) {
                kingAttackUnits[enemy] += pop_count(att & kingZone[enemy]) * 3;
            }
        }

        /* 5. Queens */
        bb = pos->queens & own;
        while (bb) {
            int sq = lsb(bb);
            bb &= bb - 1ULL;
            int idx = pstIndex(sq, c);
            mgScore[c] += mgVal[5] + mg_queen[idx];
            egScore[c] += egVal[5] + eg_queen[idx];
            phase += 4;
            npm[c] += QUEEN_VALUE;

            uint64_t att = get_rook_attacks(sq, pos->allPieces) | get_bishop_attacks(sq, pos->allPieces);
            int mob = pop_count(att & mobSafe);
            mgScore[c] += (mob - 14) * 1;
            egScore[c] += (mob - 14) * 2;

            if (hasKing[enemy]) {
                kingAttackUnits[enemy] += pop_count(att & kingZone[enemy]) * 5;
            }
        }

        /* 6. King PST & King Safety (mg only) */
        if (hasKing[c]) {
            int sq = ksq[c];
            int idx = pstIndex(sq, c);
            mgScore[c] += mg_king[idx];
            egScore[c] += eg_king[idx];

            int kr = sq / 8;
            int kf = sq % 8;
            int relRank = (c == 0) ? kr : (7 - kr);
            int dir = (c == 0) ? 1 : -1;

            for (int f = kf - 1; f <= kf + 1; f++) {
                if (f < 0 || f > 7) continue;

                if (relRank <= 1) {
                    int r1 = kr + dir;
                    int r2 = kr + 2 * dir;
                    if (r1 >= 0 && r1 < 8 && (ownPawns & (1ULL << (r1 * 8 + f)))) {
                        mgScore[c] += 12;
                    } else if (r2 >= 0 && r2 < 8 && (ownPawns & (1ULL << (r2 * 8 + f)))) {
                        mgScore[c] += 6;
                    }
                }

                if (!(ownPawns & fileBB[f])) {
                    mgScore[c] -= 15;
                }
            }
        }
    }

    /* King-zone attack penalty (mg only) */
    for (int c = 0; c < 2; c++) {
        if (hasKing[c]) {
            int u = kingAttackUnits[c];
            int pen = (u * u) / 2;
            if (pen > 400) pen = 400;
            mgScore[c] -= pen;
        }
    }

    if (phase > 24) phase = 24;
    int mg = mgScore[0] - mgScore[1];
    int eg = egScore[0] - egScore[1];
    int score = (mg * phase + eg * (24 - phase)) / 24;

    /* Tempo bonus */
    score += (pos->sideToMove == WHITE) ? 10 : -10;

    /* Endgame rules */
    if (allPawns == 0 && pos->rooks == 0 && pos->queens == 0) {
        int wMinors = pop_count((pos->knights | pos->bishops) & pos->whitePieces);
        int bMinors = pop_count((pos->knights | pos->bishops) & pos->blackPieces);
        if (wMinors <= 1 && bMinors <= 1) {
            return 0;
        }
    }

    if (score > 0 && pawnsByColor[0] == 0 && npm[0] - npm[1] < 400) {
        score /= 4;
    } else if (score < 0 && pawnsByColor[1] == 0 && npm[1] - npm[0] < 400) {
        score /= 4;
    }

    if (hasKing[0] && hasKing[1]) {
        if (pawnsByColor[1] == 0 && npm[0] - npm[1] >= 400) {
            score += 10 * centerDist(ksq[1]) + 4 * (14 - manhattanDist(ksq[0], ksq[1]));
        } else if (pawnsByColor[0] == 0 && npm[1] - npm[0] >= 400) {
            score -= 10 * centerDist(ksq[0]) + 4 * (14 - manhattanDist(ksq[0], ksq[1]));
        }
    }

    return score;
}
