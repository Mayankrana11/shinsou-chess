#include <stdio.h>
#include <assert.h>
#include "../board/board.h"
#include "../engine/eval.h"
#include "../fen/fen.h"
#include "../engine/tt.h"
#include "../utils/constants.h"

void test_starting_position(void) {
    Position pos;
    initBoard(&pos);
    pos.hash = computeHash(&pos);
    int score = evaluate(&pos);
    printf("Starting position score: %d\n", score);
    assert(score > -100 && score < 100);
}

void test_material_advantage(void) {
    Position pos;
    parseFEN(&pos, "4q3/8/8/8/8/8/8/4K3 w - - 0 1");
    pos.hash = computeHash(&pos);
    int score = evaluate(&pos);
    printf("Black extra queen score: %d\n", score);
    assert(score < -800);

    parseFEN(&pos, "4k3/8/8/8/8/8/8/4Q3 w - - 0 1");
    pos.hash = computeHash(&pos);
    score = evaluate(&pos);
    printf("White extra queen score: %d\n", score);
    assert(score > 800);
}

void test_pst_knights(void) {
    Position pos;

    clearBoard(&pos);
    pos.sideToMove = WHITE;
    pos.board[7][4] = WKING;
    pos.board[0][7] = BKING;
    pos.board[6][7] = WPAWN;
    pos.board[3][3] = WKNIGHT;
    pos.whiteKingRow = 7; pos.whiteKingCol = 4;
    pos.blackKingRow = 0; pos.blackKingCol = 7;
    syncBitboards(&pos);
    pos.hash = computeHash(&pos);
    int s1 = evaluate(&pos);

    clearBoard(&pos);
    pos.sideToMove = WHITE;
    pos.board[7][4] = WKING;
    pos.board[0][7] = BKING;
    pos.board[6][7] = WPAWN;
    pos.board[7][0] = WKNIGHT;
    pos.whiteKingRow = 7; pos.whiteKingCol = 4;
    pos.blackKingRow = 0; pos.blackKingCol = 7;
    syncBitboards(&pos);
    pos.hash = computeHash(&pos);
    int s2 = evaluate(&pos);

    printf("Knight center: %d, Knight edge: %d\n", s1, s2);
    assert(s1 > s2);
}

static Position mirrorPosition(const Position* p) {
    Position m;
    clearBoard(&m);
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            m.board[7 - r][c] = -p->board[r][c];
        }
    }
    m.sideToMove = -p->sideToMove;
    m.whiteKingMoved = p->blackKingMoved;
    m.blackKingMoved = p->whiteKingMoved;
    m.whiteLeftRookMoved = p->blackLeftRookMoved;
    m.whiteRightRookMoved = p->blackRightRookMoved;
    m.blackLeftRookMoved = p->whiteLeftRookMoved;
    m.blackRightRookMoved = p->whiteRightRookMoved;
    if (p->enPassantRow >= 0) {
        m.enPassantRow = 7 - p->enPassantRow;
        m.enPassantCol = p->enPassantCol;
    } else {
        m.enPassantRow = -1;
        m.enPassantCol = -1;
    }
    m.halfmoveClock = p->halfmoveClock;
    m.fullmoveNumber = p->fullmoveNumber;
    syncBitboards(&m);
    m.hash = computeHash(&m);
    return m;
}

void test_mirror_symmetry(void) {
    const char* fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"
    };

    for (int i = 0; i < 4; i++) {
        Position p;
        parseFEN(&p, fens[i]);
        Position m = mirrorPosition(&p);
        int sp = evaluate(&p);
        int sm = evaluate(&m);
        printf("Mirror test %d: eval=%d, mirrored=%d\n", i, sp, sm);
        assert(sp == -sm);
    }
}

void test_passed_pawn(void) {
    Position p1, p2;
    parseFEN(&p1, "4k3/8/8/3P4/8/8/8/4K3 w - - 0 1");
    parseFEN(&p2, "4k3/8/2p5/3P4/8/8/8/4K3 w - - 0 1");
    int s1 = evaluate(&p1);
    int s2 = evaluate(&p2);
    printf("Passed pawn test: passed=%d, blocked=%d\n", s1, s2);
    assert(s1 > s2);
}

int main(void) {
    initZobrist();
    initTT();
    printf("Running Evaluation Tests...\n");
    test_starting_position();
    test_material_advantage();
    test_pst_knights();
    test_mirror_symmetry();
    test_passed_pawn();
    printf("All Evaluation Tests Passed!\n");
    return 0;
}
