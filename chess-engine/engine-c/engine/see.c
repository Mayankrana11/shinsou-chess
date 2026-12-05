#include "see.h"
#include "../board/board.h"
#include "../movegen/attacks.h"
#include "../utils/bitboard.h"
#include "../utils/constants.h"

static const int SEE_VALUES[7] = { 0, 100, 320, 330, 500, 900, 20000 };

static inline int max_int(int a, int b) {
    return a > b ? a : b;
}

int see(const Position* pos, const Move* m) {
    if (m->type != MOVE_NORMAL) return 0;

    int target = pos->board[m->toRow][m->toCol];
    if (target == EMPTY) return 0;

    int piece = pos->board[m->fromRow][m->fromCol];
    if (piece == EMPTY) return 0;

    int fromSq = square_to_index(m->fromRow, m->fromCol);
    int toSq = square_to_index(m->toRow, m->toCol);

    uint64_t fromSet = 1ULL << fromSq;
    uint64_t occ = pos->allPieces;
    uint64_t attadef = attackersTo(pos, toSq, occ);
    uint64_t diag = pos->bishops | pos->queens;
    uint64_t orth = pos->rooks | pos->queens;

    uint64_t typeBB[7];
    typeBB[0] = 0;
    typeBB[1] = pos->pawns;
    typeBB[2] = pos->knights;
    typeBB[3] = pos->bishops;
    typeBB[4] = pos->rooks;
    typeBB[5] = pos->queens;
    typeBB[6] = pos->kings;

    int aPiece = piece < 0 ? -piece : piece;
    int tPiece = target < 0 ? -target : target;
    int side = pos->sideToMove;

    int gain[32];
    int d = 0;
    gain[0] = SEE_VALUES[tPiece];

    do {
        d++;
        side = -side;
        gain[d] = SEE_VALUES[aPiece] - gain[d - 1];
        if (max_int(-gain[d - 1], gain[d]) < 0) break;

        attadef ^= fromSet;
        occ ^= fromSet;
        attadef |= ((get_bishop_attacks(toSq, occ) & diag)
                  | (get_rook_attacks(toSq, occ) & orth)) & occ;

        uint64_t cand = attadef & occ & (side == WHITE ? pos->whitePieces : pos->blackPieces);
        fromSet = 0;
        for (int t = 1; t <= 6; t++) {
            uint64_t subset = cand & typeBB[t];
            if (subset) {
                fromSet = subset & (~subset + 1ULL);
                aPiece = t;
                break;
            }
        }
    } while (fromSet && d < 31);

    while (--d) {
        gain[d - 1] = -max_int(-gain[d - 1], gain[d]);
    }
    return gain[0];
}
