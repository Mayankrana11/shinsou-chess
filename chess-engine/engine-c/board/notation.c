#include "notation.h"
#include "../movegen/movegen.h"
#include "../utils/constants.h"
#include <string.h>

void moveToUCI(const Move* m, char out[6]) {
    out[0] = (char)('a' + m->fromCol);
    out[1] = (char)('8' - m->fromRow);
    out[2] = (char)('a' + m->toCol);
    out[3] = (char)('8' - m->toRow);
    int idx = 4;
    if (m->type == MOVE_PROMOTION || m->promotion != 0) {
        int p = m->promotion < 0 ? -m->promotion : m->promotion;
        char pc = 'q';
        if (p == WROOK) pc = 'r';
        else if (p == WBISHOP) pc = 'b';
        else if (p == WKNIGHT) pc = 'n';
        out[idx++] = pc;
    }
    out[idx] = '\0';
}

int parseUCIMove(Position* pos, const char* str, Move* out) {
    if (!str || strlen(str) < 4) return 0;

    char fcChar = str[0];
    char frChar = str[1];
    char tcChar = str[2];
    char trChar = str[3];

    if (fcChar < 'a' || fcChar > 'h' || tcChar < 'a' || tcChar > 'h') return 0;
    if (frChar < '1' || frChar > '8' || trChar < '1' || trChar > '8') return 0;

    int fromCol = fcChar - 'a';
    int fromRow = '8' - frChar;
    int toCol = tcChar - 'a';
    int toRow = '8' - trChar;

    int promoType = 0;
    char pc = str[4];
    if (pc == 'q' || pc == 'Q') promoType = WQUEEN;
    else if (pc == 'r' || pc == 'R') promoType = WROOK;
    else if (pc == 'b' || pc == 'B') promoType = WBISHOP;
    else if (pc == 'n' || pc == 'N') promoType = WKNIGHT;

    Move moves[MAX_MOVES];
    int count = generateLegalMoves(pos, moves);

    for (int i = 0; i < count; i++) {
        Move* m = &moves[i];
        if (m->fromRow == fromRow && m->fromCol == fromCol &&
            m->toRow == toRow && m->toCol == toCol) {
            if (m->type == MOVE_PROMOTION || m->promotion != 0) {
                int targetPromo = promoType ? promoType : WQUEEN;
                int mPromo = m->promotion < 0 ? -m->promotion : m->promotion;
                if (mPromo == targetPromo) {
                    if (out) *out = *m;
                    return 1;
                }
            } else {
                if (out) *out = *m;
                return 1;
            }
        }
    }

    return 0;
}
