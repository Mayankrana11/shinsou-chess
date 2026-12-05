#include <stdio.h>
#include <string.h>
#include <emscripten.h>
#include "board/board.h"
#include "board/notation.h"
#include "movegen/movegen.h"
#include "fen/fen.h"
#include "engine/search.h"
#include "engine/ordering.h"
#include "engine/tt.h"
#include "utils/constants.h"

/* Global position to avoid repeated allocation */
Position global_pos;
static int engine_initialized = 0;

static void ensure_initialized(void) {
    if (!engine_initialized) {
        initZobrist();
        initTT();
        engine_initialized = 1;
    }
}

EMSCRIPTEN_KEEPALIVE
const char* search_position(const char* startFen, const char* moves, int timeMs, int maxDepth) {
    ensure_initialized();

    parseFEN(&global_pos, startFen);
    searchClearHistory();

    if (moves && moves[0] != '\0') {
        const char* p = moves;
        while (*p) {
            while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
            if (!*p) break;

            char tok[8];
            int len = 0;
            while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
                if (len < 7) tok[len++] = *p;
                p++;
            }
            tok[len] = '\0';

            Move m;
            if (!parseUCIMove(&global_pos, tok, &m)) break;
            searchPushHistory(global_pos.hash);
            makeMove(&global_pos, &m);
        }
    }

    SearchLimits limits;
    limits.maxDepth = maxDepth > 0 ? maxDepth : 64;
    limits.timeLimitMs = timeMs > 0 ? timeMs : 1500;

    SearchResult res;
    searchPosition(&global_pos, &limits, &res);

    static char out[128];
    if (res.bestMove.fromRow < 0) {
        snprintf(out, sizeof(out), "-1,-1,-1,-1,-,0,0,0");
        return out;
    }

    char promo = '-';
    if (res.bestMove.type == MOVE_PROMOTION || res.bestMove.promotion != 0) {
        int pr = res.bestMove.promotion < 0 ? -res.bestMove.promotion : res.bestMove.promotion;
        if (pr == WQUEEN) promo = 'q';
        else if (pr == WROOK) promo = 'r';
        else if (pr == WBISHOP) promo = 'b';
        else if (pr == WKNIGHT) promo = 'n';
    }

    snprintf(out, sizeof(out), "%d,%d,%d,%d,%c,%d,%d,%llu",
             res.bestMove.fromRow, res.bestMove.fromCol,
             res.bestMove.toRow, res.bestMove.toCol,
             promo, res.score, res.depth,
             (unsigned long long)res.nodes);
    return out;
}

EMSCRIPTEN_KEEPALIVE
const char* get_best_move(const char* fen) {
    return search_position(fen, "", 1500, 64);
}
