#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../board/board.h"
#include "../board/notation.h"
#include "../movegen/movegen.h"
#include "../engine/search.h"
#include "../engine/see.h"
#include "../engine/tt.h"
#include "../fen/fen.h"
#include "../utils/constants.h"

void test_capture_search(void) {
    printf("Testing Capture Search...\n");
    Position pos;
    clearBoard(&pos);
    pos.sideToMove = WHITE;
    pos.board[7][4] = WKING;
    pos.board[0][4] = BKING;
    pos.board[3][3] = BQUEEN;
    pos.whiteKingRow = 7; pos.whiteKingCol = 4;
    pos.blackKingRow = 0; pos.blackKingCol = 4;
    pos.board[7][3] = WROOK;
    pos.hash = computeHash(&pos);

    Move bestMove;
    findBestMove(&pos, 3, &bestMove);

    printf("Best move: (%d,%d) -> (%d,%d)\n", bestMove.fromRow, bestMove.fromCol, bestMove.toRow, bestMove.toCol);
    assert(bestMove.toRow == 3 && bestMove.toCol == 3);
    printf("Capture Search PASSED\n");
}

void test_mate_in_one(void) {
    printf("\nTesting Mate in One...\n");
    Position pos;
    clearBoard(&pos);
    /* Back rank mate: black king trapped, white rook delivers mate */
    pos.sideToMove = WHITE;
    pos.board[0][7] = BKING;
    pos.board[1][6] = BPAWN;    /* Blocks g7 */
    pos.board[1][7] = BPAWN;    /* Blocks h7 */
    pos.board[7][4] = WKING;
    pos.board[6][0] = WROOK;    /* Rook can go to a8 for mate */
    pos.whiteKingRow = 7; pos.whiteKingCol = 4;
    pos.blackKingRow = 0; pos.blackKingCol = 7;
    pos.hash = computeHash(&pos);

    Move bestMove;
    findBestMove(&pos, 3, &bestMove);

    printf("Best move: (%d,%d) -> (%d,%d)\n", bestMove.fromRow, bestMove.fromCol, bestMove.toRow, bestMove.toCol);
    /* Rook to back rank (row 0) delivers mate */
    assert(bestMove.toRow == 0);
    printf("Mate in One PASSED\n");
}

void test_quiescence_horizon(void) {
    printf("\nTesting Quiescence Search (Horizon Effect)...\n");
    Position pos;
    clearBoard(&pos);
    pos.sideToMove = WHITE;
    pos.board[7][4] = WKING;
    pos.board[0][4] = BKING;

    /* White Queen on d1, Black Queen on d2 */
    pos.board[7][3] = WQUEEN;
    pos.board[6][3] = BQUEEN;

    pos.whiteKingRow = 7; pos.whiteKingCol = 4;
    pos.blackKingRow = 0; pos.blackKingCol = 4;

    /* Add another black piece to capture white queen */
    pos.board[7][2] = BROOK; /* Rook on c1 */
    pos.hash = computeHash(&pos);

    Move bestMove;
    int score = findBestMove(&pos, 1, &bestMove);

    printf("Depth 1 score: %d\n", score);
    printf("Best move: (%d,%d) -> (%d,%d)\n", bestMove.fromRow, bestMove.fromCol, bestMove.toRow, bestMove.toCol);

    /* The score should not be a massive +900 because quiescence sees the recapture. */
    assert(score < 500);
    printf("Quiescence Horizon Test PASSED\n");
}

void test_see(void) {
    printf("\nTesting Static Exchange Evaluation (SEE)...\n");
    Position pos;
    Move m;

    parseFEN(&pos, "1k1r4/1pp4p/p7/4p3/8/P5P1/1PP4P/2K1R3 w - - 0 1");
    assert(parseUCIMove(&pos, "e1e5", &m));
    int s1 = see(&pos, &m);
    printf("Re1xe5 SEE = %d (expected 100)\n", s1);
    assert(s1 == 100);

    parseFEN(&pos, "1k1r3q/1ppn3p/p4b2/4p3/8/P2N2P1/1PP1R1BP/2K1Q3 w - - 0 1");
    assert(parseUCIMove(&pos, "d3e5", &m));
    int s2 = see(&pos, &m);
    printf("Nd3xe5 SEE = %d (expected -220)\n", s2);
    assert(s2 == -220);

    printf("SEE Tests PASSED\n");
}

void test_repetition(void) {
    printf("\nTesting Repetition Detection...\n");
    Position pos;
    initBoard(&pos);
    searchClearHistory();

    const char* seq[] = { "g1f3", "g8f6", "f3g1", "f6g8" };
    for (int i = 0; i < 4; i++) {
        Move m;
        assert(parseUCIMove(&pos, seq[i], &m));
        searchPushHistory(pos.hash);
        makeMove(&pos, &m);
    }

    assert(searchIsRepetition(&pos) == 1);
    searchClearHistory();
    assert(searchIsRepetition(&pos) == 0);
    printf("Repetition Tests PASSED\n");
}

void test_scholars_mate(void) {
    printf("\nTesting Mate Search (h5f7)...\n");
    Position pos;
    parseFEN(&pos, "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4");
    initTT();
    searchClearHistory();

    Move bestMove;
    int score = findBestMove(&pos, 4, &bestMove);
    char uci[6];
    moveToUCI(&bestMove, uci);
    printf("Best move: %s, score: %d\n", uci, score);
    assert(strcmp(uci, "h5f7") == 0);
    assert(score >= 99000);
    printf("Mate Search PASSED\n");
}

static void verifyConsistencyRecursive(Position* pos, int depth) {
    assert(pos->hash == computeHash(pos));

    Position check = *pos;
    syncBitboards(&check);
    assert(pos->whitePieces == check.whitePieces);
    assert(pos->blackPieces == check.blackPieces);
    assert(pos->allPieces == check.allPieces);
    assert(pos->pawns == check.pawns);
    assert(pos->knights == check.knights);
    assert(pos->bishops == check.bishops);
    assert(pos->rooks == check.rooks);
    assert(pos->queens == check.queens);
    assert(pos->kings == check.kings);

    if (depth == 0) return;

    Move moves[MAX_MOVES];
    int count = generateLegalMoves(pos, moves);
    for (int i = 0; i < count; i++) {
        makeMove(pos, &moves[i]);
        verifyConsistencyRecursive(pos, depth - 1);
        undoMove(pos, &moves[i]);
    }
}

void test_hash_and_bitboard_consistency(void) {
    printf("\nTesting Hash & Bitboard Consistency (Kiwipete depth 3)...\n");
    Position pos;
    parseFEN(&pos, "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    verifyConsistencyRecursive(&pos, 3);
    printf("Hash & Bitboard Consistency PASSED\n");
}

void test_generate_captures(void) {
    printf("\nTesting generateCaptures vs filtered pseudo-legal moves...\n");
    const char* fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"
    };

    for (int f = 0; f < 4; f++) {
        Position pos;
        parseFEN(&pos, fens[f]);

        Move pseudo[MAX_MOVES];
        int pCount = generatePseudoLegalMoves(&pos, pseudo);

        Move expected[MAX_MOVES];
        int eCount = 0;
        for (int i = 0; i < pCount; i++) {
            if (pseudo[i].captured != EMPTY || pseudo[i].type == MOVE_PROMOTION) {
                expected[eCount++] = pseudo[i];
            }
        }

        Move caps[MAX_MOVES];
        int cCount = generateCaptures(&pos, caps);
        assert(cCount == eCount);

        for (int i = 0; i < eCount; i++) {
            int found = 0;
            for (int j = 0; j < cCount; j++) {
                if (caps[j].fromRow == expected[i].fromRow &&
                    caps[j].fromCol == expected[i].fromCol &&
                    caps[j].toRow == expected[i].toRow &&
                    caps[j].toCol == expected[i].toCol &&
                    caps[j].promotion == expected[i].promotion) {
                    found = 1;
                    break;
                }
            }
            assert(found);
        }
    }
    printf("generateCaptures Tests PASSED\n");
}

int main(void) {
    initZobrist();
    initTT();
    printf("Running Search Tests...\n");
    test_capture_search();
    test_mate_in_one();
    test_quiescence_horizon();
    test_see();
    test_repetition();
    test_scholars_mate();
    test_hash_and_bitboard_consistency();
    test_generate_captures();
    printf("\nAll Search Tests Passed!\n");
    return 0;
}
