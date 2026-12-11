#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <pthread.h>
#include "board.h"
#include "fen.h"
#include "search.h"
#include "movegen.h"
#include "evaluation.h"
#include "zobrist.h"
#include "san.h"
#include "bitboards.h"
#include "coords.h"
#include "render.h"
#include "magics.h"

static const char *AUTHOR      = "Felipe Lecot";
static const char *ENGINE_NAME = "Hex Chess Engine";
static const int DEFAULT_DEPTH = 5;
static const int MAX_DEPTH     = 64;

static void printEngineInfo(void) {
    printf("id name %s\n", ENGINE_NAME);
    printf("id author %s\n", AUTHOR);
    printf("uciok\n");
}

static void parsePosition(const char *cmd, Board *board) {
    const char *p = cmd + 9; // skip "position "

    if (strncmp(p, "startpos", 8) == 0) {
        setFen(board, START_HEX_FEN);
        p += 8;
    } else if (strncmp(p, "fen", 3) == 0) {
        p += 4;
        setFen(board, p);
        // Advance past the FEN string (5 spaces = 5 sections)
        int spaces = 0;
        while (*p && spaces < 5) { if (*p++ == ' ') spaces++; }
    } else {
        return;
    }

    const char *moves = strstr(p, "moves");
    if (moves) {
        moves += 6;
        while (*moves) {
            while (*moves == ' ') moves++;
            if (!*moves) break;
            const char *end = moves;
            while (*end && *end != ' ') end++;
            char san[8] = {0};
            strncpy(san, moves, (size_t)(end - moves));
            pushSan(board, san);
            moves = end;
        }
    }
}

static volatile int g_stop;
static pthread_t g_searchThread;
static int g_searchRunning = 0;

typedef struct {
    Board board;
    int maxDepth;
    SearchContext ctx;
} GoJob;

static GoJob g_job;

static void *runSearch(void *arg) {
    (void)arg;
    clock_t start = clock();
    int totalNodes = 0;
    int eval = 0;
    Move completed;
    memset(&completed, 0, sizeof(completed));
    bool haveCompleted = false;

    for (int depth = 1; depth <= g_job.maxDepth; depth++) {
        g_job.ctx.stop = (depth == 1) ? NULL : &g_stop;
        eval = search(g_job.board, depth, &g_job.ctx);
        totalNodes += g_job.ctx.nodesSearched;

        double ms = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
        char san[8] = {0};
        moveToSan(g_job.ctx.bestMove, san);
        printf("info depth %d time %.0f nodes %d score cp %d pv %s\n",
               depth, ms, totalNodes, eval, san);
        fflush(stdout);

        completed = g_job.ctx.bestMove;
        haveCompleted = true;

        if (g_stop)
            break;
    }

    if (!haveCompleted) {
        Move legal[512];
        Board copy = g_job.board;
        if (legalMoves(&copy, legal) > 0)
            completed = legal[0];
    }

    char san[8] = {0};
    moveToSan(completed, san);
    if (san[0])
        printf("bestmove %s\n", san);
    else
        printf("bestmove 0000\n");
    fflush(stdout);
    return NULL;
}

static void stopSearch(void) {
    if (!g_searchRunning)
        return;
    g_stop = 1;
    pthread_join(g_searchThread, NULL);
    g_searchRunning = 0;
}

static void parseGo(const char *cmd, Board board) {
    int maxDepth = DEFAULT_DEPTH;
    const char *p = strstr(cmd, "depth");
    if (p) {
        p += 5;
        while (*p == ' ') p++;
        int parsed = atoi(p);
        if (parsed > 0 && parsed <= MAX_DEPTH) maxDepth = parsed;
    } else if (strstr(cmd, "infinite")) {
        maxDepth = MAX_DEPTH;
    }

    stopSearch();
    g_stop = 0;
    memset(&g_job, 0, sizeof(g_job));
    g_job.board = board;
    g_job.maxDepth = maxDepth;

    if (pthread_create(&g_searchThread, NULL, runSearch, NULL) == 0)
        g_searchRunning = 1;
    else
        runSearch(NULL);
}

int main(void) {
    srand((unsigned)time(NULL));

    // Initialise all subsystems.
    initCoords();
    initBitboards();
    initMagics();
    initZobrist();
    initEvaluation();

    setbuf(stdin,  NULL);
    setbuf(stdout, NULL);

    char input[2000];
    Board board;
    setFen(&board, START_HEX_FEN);

    while (1) {
        memset(input, 0, sizeof(input));
        fflush(stdout);

        if (!fgets(input, (int)sizeof(input), stdin)) {
            if (feof(stdin)) break;
            continue;
        }

        if (input[0] == '\n' || input[0] == '\r') continue;

        // Strip trailing newline
        int ilen = (int)strlen(input);
        while (ilen > 0 && (input[ilen-1] == '\n' || input[ilen-1] == '\r'))
            input[--ilen] = '\0';

        if (strncmp(input, "uci", 3) == 0) {
            printEngineInfo();
        } else if (strncmp(input, "isready", 7) == 0) {
            printf("readyok\n");
        } else if (strncmp(input, "ucinewgame", 10) == 0) {
            stopSearch();
            setFen(&board, START_HEX_FEN);
        } else if (strncmp(input, "position", 8) == 0) {
            stopSearch();
            parsePosition(input, &board);
        } else if (strncmp(input, "go", 2) == 0) {
            parseGo(input, board);
        } else if (strncmp(input, "fen", 3) == 0) {
            char buf[256];
            getFen(board, buf);
            printf("%s\n", buf);
            fflush(stdout);
        } else if (strncmp(input, "display", 7) == 0) {
            renderBoard(board);
        } else if (strncmp(input, "stop", 4) == 0) {
            stopSearch();
        } else if (strncmp(input, "quit", 4) == 0) {
            stopSearch();
            break;
        }
    }

    return 0;
}
