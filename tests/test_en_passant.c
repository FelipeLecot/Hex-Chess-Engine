// Regression tests for en passant. Run with `make test`.
#include <stdio.h>
#include <string.h>

#include "typedefs.h"
#include "coords.h"
#include "bitboards.h"
#include "magics.h"
#include "zobrist.h"
#include "evaluation.h"
#include "board.h"
#include "movegen.h"
#include "fen.h"

static int failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s\n", msg); failures++; } \
    else { printf("ok: %s\n", msg); } \
} while (0)

static bool playMove(Board *board, int from, int to) {
    Move moves[512];
    int n = legalMoves(board, moves);
    for (int i = 0; i < n; i++) {
        if (moves[i].fromSquare == from && moves[i].toSquare == to) {
            pushMove(board, moves[i]);
            return true;
        }
    }
    return false;
}

static int at(int q, int r) { return cubeToIndex(q, r, -q - r); }

/* A board with only the two kings, then the listed pawns. */
static Board pawnsBoard(int turn, const int *white, int nWhite, const int *black, int nBlack) {
    Board board;
    setFen(&board, turn == WHITE ? "6/7/8/9/10/11/10/9/8/7/6 w - 0 1"
                                 : "6/7/8/9/10/11/10/9/8/7/6 b - 0 1");
    board.king_w = bbSet(board.king_w, nameToIndex("a1"));
    board.king_b = bbSet(board.king_b, nameToIndex("l6"));
    for (int i = 0; i < nWhite; i++) board.pawn_w = bbSet(board.pawn_w, white[i]);
    for (int i = 0; i < nBlack; i++) board.pawn_b = bbSet(board.pawn_b, black[i]);
    computeOccupancyMasks(&board);
    char fen[256];
    getFen(board, fen);
    setFen(&board, fen); // recompute the hash from the final placement
    return board;
}

static void checkHash(Board board, const char *msg) {
    char fen[256];
    getFen(board, fen);
    Board fresh;
    setFen(&fresh, fen);
    CHECK(fresh.hash == board.hash, msg);
}

// Black double-pushes b7-b5 while another black pawn stands on c6, next to the
// ep square b6. White's a5xb6 must remove the b5 pawn, not the c6 pawn. The old
// code scanned the ep square's neighbours and removed c6.
static void testWhiteCapturesTheDoublePushedPawn(void) {
    int from = nameToIndex("b7"), to = nameToIndex("b5"), ep = nameToIndex("b6");
    int capturer = nameToIndex("a5"), other = nameToIndex("c6");
    int white[] = { capturer };
    int black[] = { from, other };
    Board board = pawnsBoard(BLACK, white, 1, black, 2);

    CHECK(playMove(&board, from, to), "black double-pushes b7-b5");
    CHECK(board.epSquare == ep, "the ep square is b6");
    CHECK(playMove(&board, capturer, ep), "white captures en passant a5xb6");
    CHECK(!bbGet(board.pawn_b, to), "the double-pushed pawn on b5 is removed");
    CHECK(bbGet(board.pawn_b, other), "the other black pawn on c6 stays");
    CHECK(bbGet(board.pawn_w, ep), "the white pawn lands on b6");
    checkHash(board, "white ep: the incremental hash matches a fresh FEN parse");
}

// The mirror case: White double-pushes, another white pawn touches the ep square
// in a direction the old scan checked first, and Black captures en passant.
static void testBlackCapturesTheDoublePushedPawn(void) {
    // A white pawn on its start square on the e-file (q = -1 starts on r = -1).
    // White pushes (0, +1, -1); a black pawn captures along (1, -1, 0).
    int q = -1, r = -1;
    int from = at(q, r), ep = at(q, r + 1), to = at(q, r + 2);
    int capturer = at(q - 1, r + 2);       // capturer + (1, -1, 0) == ep
    int other = at(q + 1, r);              // ep + (1, -1, 0): first direction the old scan tried
    int white[] = { from, other };
    int black[] = { capturer };
    Board board = pawnsBoard(WHITE, white, 2, black, 1);

    CHECK(from >= 0 && ep >= 0 && to >= 0 && capturer >= 0 && other >= 0, "test squares are on the board");
    CHECK(playMove(&board, from, to), "white double-pushes");
    CHECK(board.epSquare == ep, "the ep square is the skipped square");
    CHECK(playMove(&board, capturer, ep), "black captures en passant");
    CHECK(!bbGet(board.pawn_w, to), "the double-pushed white pawn is removed");
    CHECK(bbGet(board.pawn_w, other), "the other white pawn stays");
    CHECK(bbGet(board.pawn_b, ep), "the black pawn lands on the ep square");
    checkHash(board, "black ep: the incremental hash matches a fresh FEN parse");
}

int main(void) {
    initCoords();
    initBitboards();
    initMagics();
    initZobrist();
    initEvaluation();

    testWhiteCapturesTheDoublePushedPawn();
    testBlackCapturesTheDoublePushedPawn();

    printf("%s (%d failure%s)\n", failures ? "FAILED" : "PASSED", failures, failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
