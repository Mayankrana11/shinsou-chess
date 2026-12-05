#include "attacks.h"

uint64_t pawn_attacks[2][64];
uint64_t knight_attacks[64];
uint64_t king_attacks[64];

enum {
    RAY_N = 0,
    RAY_S = 1,
    RAY_E = 2,
    RAY_W = 3,
    RAY_NE = 4,
    RAY_NW = 5,
    RAY_SE = 6,
    RAY_SW = 7
};

static uint64_t rays[8][64];
static int attacks_initialized = 0;

static void init_pawn_attacks(void) {
    for (int sq = 0; sq < 64; sq++) {
        int r = sq / 8;
        int c = sq % 8;
        uint64_t w = 0;
        uint64_t b = 0;
        if (r + 1 < 8) {
            if (c - 1 >= 0) w |= (1ULL << ((r + 1) * 8 + (c - 1)));
            if (c + 1 < 8)  w |= (1ULL << ((r + 1) * 8 + (c + 1)));
        }
        if (r - 1 >= 0) {
            if (c - 1 >= 0) b |= (1ULL << ((r - 1) * 8 + (c - 1)));
            if (c + 1 < 8)  b |= (1ULL << ((r - 1) * 8 + (c + 1)));
        }
        pawn_attacks[0][sq] = w;
        pawn_attacks[1][sq] = b;
    }
}

static void init_knight_attacks(void) {
    int dr[] = {2, 2, -2, -2, 1, 1, -1, -1};
    int dc[] = {1, -1, 1, -1, 2, -2, 2, -2};
    for (int sq = 0; sq < 64; sq++) {
        int r = sq / 8;
        int c = sq % 8;
        uint64_t bb = 0;
        for (int i = 0; i < 8; i++) {
            int nr = r + dr[i];
            int nc = c + dc[i];
            if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
                bb |= (1ULL << (nr * 8 + nc));
            }
        }
        knight_attacks[sq] = bb;
    }
}

static void init_king_attacks(void) {
    for (int sq = 0; sq < 64; sq++) {
        int r = sq / 8;
        int c = sq % 8;
        uint64_t bb = 0;
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;
                int nr = r + dr;
                int nc = c + dc;
                if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
                    bb |= (1ULL << (nr * 8 + nc));
                }
            }
        }
        king_attacks[sq] = bb;
    }
}

static void init_rays(void) {
    static const int dr[8] = {  1, -1,  0,  0,  1,  1, -1, -1 };
    static const int dc[8] = {  0,  0,  1, -1,  1, -1,  1, -1 };

    for (int d = 0; d < 8; d++) {
        for (int sq = 0; sq < 64; sq++) {
            int r = sq / 8;
            int c = sq % 8;
            uint64_t bb = 0;
            for (int dist = 1; dist < 8; dist++) {
                int nr = r + dr[d] * dist;
                int nc = c + dc[d] * dist;
                if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) break;
                bb |= (1ULL << (nr * 8 + nc));
            }
            rays[d][sq] = bb;
        }
    }
}

uint64_t get_rook_attacks(int sq, uint64_t occupancy) {
    uint64_t attacks = 0;
    uint64_t a, b;

    /* North (+8, positive) */
    a = rays[RAY_N][sq];
    b = a & occupancy;
    if (b) a ^= rays[RAY_N][lsb(b)];
    attacks |= a;

    /* South (-8, negative) */
    a = rays[RAY_S][sq];
    b = a & occupancy;
    if (b) a ^= rays[RAY_S][msb(b)];
    attacks |= a;

    /* East (+1, positive) */
    a = rays[RAY_E][sq];
    b = a & occupancy;
    if (b) a ^= rays[RAY_E][lsb(b)];
    attacks |= a;

    /* West (-1, negative) */
    a = rays[RAY_W][sq];
    b = a & occupancy;
    if (b) a ^= rays[RAY_W][msb(b)];
    attacks |= a;

    return attacks;
}

uint64_t get_bishop_attacks(int sq, uint64_t occupancy) {
    uint64_t attacks = 0;
    uint64_t a, b;

    /* North-East (+9, positive) */
    a = rays[RAY_NE][sq];
    b = a & occupancy;
    if (b) a ^= rays[RAY_NE][lsb(b)];
    attacks |= a;

    /* North-West (+7, positive) */
    a = rays[RAY_NW][sq];
    b = a & occupancy;
    if (b) a ^= rays[RAY_NW][lsb(b)];
    attacks |= a;

    /* South-East (-7, negative) */
    a = rays[RAY_SE][sq];
    b = a & occupancy;
    if (b) a ^= rays[RAY_SE][msb(b)];
    attacks |= a;

    /* South-West (-9, negative) */
    a = rays[RAY_SW][sq];
    b = a & occupancy;
    if (b) a ^= rays[RAY_SW][msb(b)];
    attacks |= a;

    return attacks;
}

void init_attacks(void) {
    if (attacks_initialized) return;
    attacks_initialized = 1;
    init_pawn_attacks();
    init_knight_attacks();
    init_king_attacks();
    init_rays();
}
