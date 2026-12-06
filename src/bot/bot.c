#include "bot.h"

#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "display.h"
#include "move.h"
#include "vector.h"


static const int CENTER_BONUS[64] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 0,
    0, 1, 2, 2, 2, 2, 1, 0,
    0, 1, 2, 3, 3, 2, 1, 0,
    0, 1, 2, 3, 3, 2, 1, 0,
    0, 1, 2, 2, 2, 2, 1, 0,
    0, 1, 1, 1, 1, 1, 1, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
};

static int scorePieceBitboard(U64 bitboard, int base)
{
    int score = 0;
    while (bitboard)
    {
        int sq = __builtin_ctzll(bitboard);
        score += base + CENTER_BONUS[sq];
        bitboard &= bitboard - 1;
    }
    return score;
}

int evalBoard(const Game *game)
{
    int res = 0;
    res += scorePieceBitboard(game->bitboard.WPawn, 10);
    res += scorePieceBitboard(game->bitboard.WKnight, 30);
    res += scorePieceBitboard(game->bitboard.WBishop, 30);
    res += scorePieceBitboard(game->bitboard.WRook, 50);
    res += scorePieceBitboard(game->bitboard.WQueen, 200);
    res += __builtin_popcountll(game->bitboard.WKing) * 10000;

    res -= scorePieceBitboard(game->bitboard.BPawn, 10);
    res -= scorePieceBitboard(game->bitboard.BKnight, 30);
    res -= scorePieceBitboard(game->bitboard.BBishop, 30);
    res -= scorePieceBitboard(game->bitboard.BRook, 50);
    res -= scorePieceBitboard(game->bitboard.BQueen, 200);
    res -= __builtin_popcountll(game->bitboard.BKing) * 10000;
    return res;
}

static int alphaBetaRecursive(Game *game, int depth, int alpha, int beta,
                              enum COLOR isWhite);

typedef struct {
    Game game;
    int src;
    int dst;
    int depth;
    int alpha;
    int beta;
    enum COLOR isWhite;
    int score;
} AlphaBetaThreadData;

typedef struct {
    int src;
    int dst;
} MoveCandidate;

static int getThreadLimit(size_t candidateCount)
{
    long cpuCount = sysconf(_SC_NPROCESSORS_ONLN);
    int limit = 1;
    if (cpuCount > 1)
    {
        limit = (int)cpuCount;
    }
    if (limit > 4)
    {
        limit = 4;
    }
    if ((size_t)limit > candidateCount)
    {
        limit = (int)candidateCount;
    }
    return limit > 0 ? limit : 1;
}

static int evaluateMoveAtDepth(const Game *game, int src, int dst, int depth,
                                int alpha, int beta, enum COLOR isWhite)
{
    Game localGame = *game;
    Move move;
    createMove(&localGame, src, dst, &move);
    doMovement(&localGame, &move);

    if (isInCheck(&localGame, isWhite))
    {
        return (isWhite == WHITE) ? INT_MIN : INT_MAX;
    }

    if (depth <= 1)
    {
        return evalBoard(&localGame);
    }

    return alphaBetaRecursive(&localGame, depth - 1, alpha, beta,
                              (isWhite == WHITE) ? BLACK : WHITE);
}

static MoveCandidate *collectCandidates(const Game *game, enum COLOR isWhite,
                                       size_t *outCount)
{
    size_t capacity = 16;
    size_t count = 0;
    MoveCandidate *candidates = calloc(capacity, sizeof(*candidates));
    if (!candidates)
    {
        return NULL;
    }

    for (size_t i = 0; i < BOARD_SIZE; i++)
    {
        for (size_t j = 0; j < BOARD_SIZE; j++)
        {
            int src = i * 8 + j;
            Piece piece = getPieceFromGame(game, src);
            if (piece.name == EMPTY || piece.color != isWhite)
                continue;

            Vector *vector = getMoveFromPiece((Game *)game, src);
            if (vector == NULL)
            {
                continue;
            }

            for (size_t k = 0; k < vector->size; k++)
            {
                int dst = vector->data[k];
                Game test_game = *game;
                Move move;
                createMove(&test_game, src, dst, &move);
                doMovement(&test_game, &move);

                if (!isInCheck(&test_game, isWhite))
                {
                    if (count == capacity)
                    {
                        capacity *= 2;
                        MoveCandidate *tmp = realloc(candidates,
                                                     capacity * sizeof(*candidates));
                        if (!tmp)
                        {
                            free(candidates);
                            free_vector(vector);
                            return NULL;
                        }
                        candidates = tmp;
                    }
                    candidates[count].src = src;
                    candidates[count].dst = dst;
                    count++;
                }
            }
            free_vector(vector);
        }
    }

    *outCount = count;
    return candidates;
}

static int alphaBetaRecursive(Game *game, int depth, int alpha, int beta,
                              enum COLOR isWhite)
{
    if (depth == 0)
    {
        return evalBoard(game);
    }

    int best = (isWhite == WHITE) ? INT_MIN : INT_MAX;
    int foundMove = 0;
    int cutoff = 0;

    for (size_t i = 0; i < BOARD_SIZE && !cutoff; i++)
    {
        for (size_t j = 0; j < BOARD_SIZE && !cutoff; j++)
        {
            int src = i * 8 + j;
            Piece piece = getPieceFromGame(game, src);
            if (piece.name == EMPTY || piece.color != isWhite)
                continue;

            Vector *vector = getMoveFromPiece(game, src);
            if (vector == NULL)
            {
                continue;
            }

            for (size_t k = 0; k < vector->size; k++)
            {
                int dst = vector->data[k];
                Move move;
                createMove(game, src, dst, &move);
                doMovement(game, &move);

                if (isInCheck(game, isWhite))
                {
                    undoMovement(game, &move);
                    continue;
                }

                enum COLOR nextColor = (isWhite == WHITE) ? BLACK : WHITE;
                int val = alphaBetaRecursive(game, depth - 1, alpha, beta,
                                            nextColor);
                undoMovement(game, &move);
                foundMove = 1;

                if (isWhite == WHITE)
                {
                    if (val > best)
                    {
                        best = val;
                    }
                    if (best > alpha)
                    {
                        alpha = best;
                    }
                    if (beta <= alpha)
                    {
                        cutoff = 1;
                        break;
                    }
                }
                else
                {
                    if (val < best)
                    {
                        best = val;
                    }
                    if (best < beta)
                    {
                        beta = best;
                    }
                    if (beta <= alpha)
                    {
                        cutoff = 1;
                        break;
                    }
                }
            }
            free_vector(vector);
        }
    }

    if (!foundMove)
    {
        if (isInCheck(game, isWhite))
        {
            return (isWhite == WHITE) ? -100000 + depth : 100000 - depth;
        }
        return 0;
    }

    return best;
}

static void *alphaBetaThread(void *arg)
{
    AlphaBetaThreadData *data = (AlphaBetaThreadData *)arg;
    if (data == NULL)
    {
        return NULL;
    }

    data->score = evaluateMoveAtDepth(&data->game, data->src, data->dst,
                                      data->depth, data->alpha, data->beta,
                                      data->isWhite);
    return arg;
}

int alphaBeta(Game *game, int depth, int alpha, int beta,
              enum COLOR isWhite, int *startPos, int *destPos,
              int returnMove)
{
    if (startPos != NULL)
    {
        *startPos = -1;
    }
    if (destPos != NULL)
    {
        *destPos = -1;
    }

    if (depth == 0)
    {
        return evalBoard(game);
    }

    int best = (isWhite == WHITE) ? INT_MIN : INT_MAX;
    int foundMove = 0;

    if (!returnMove)
    {
        return alphaBetaRecursive(game, depth, alpha, beta, isWhite);
    }

    size_t candidateCount = 0;
    MoveCandidate *candidates = collectCandidates(game, isWhite, &candidateCount);
    if (!candidates)
    {
        return INT_MIN;
    }
    if (candidateCount == 0)
    {
        free(candidates);
        return evalBoard(game);
    }

    int threadLimit = getThreadLimit(candidateCount);
    pthread_t *threads = calloc((size_t)threadLimit, sizeof(*threads));
    AlphaBetaThreadData *threadData = calloc((size_t)threadLimit, sizeof(*threadData));
    char *threadCreated = calloc((size_t)threadLimit, sizeof(*threadCreated));
    if (threads == NULL || threadData == NULL || threadCreated == NULL)
    {
        free(candidates);
        free(threads);
        free(threadData);
        free(threadCreated);
        return INT_MIN;
    }

    enum COLOR nextColor = (isWhite == WHITE) ? BLACK : WHITE;
    for (size_t batchStart = 0; batchStart < candidateCount; batchStart += (size_t)threadLimit)
    {
        size_t batchSize = candidateCount - batchStart;
        if (batchSize > (size_t)threadLimit)
        {
            batchSize = (size_t)threadLimit;
        }

        memset(threadCreated, 0, (size_t)threadLimit * sizeof(*threadCreated));
        for (size_t batchIndex = 0; batchIndex < batchSize; batchIndex++)
        {
            size_t candidateIndex = batchStart + batchIndex;
            int src = candidates[candidateIndex].src;
            int dst = candidates[candidateIndex].dst;
            threadData[batchIndex].game = *game;
            threadData[batchIndex].src = src;
            threadData[batchIndex].dst = dst;
            threadData[batchIndex].depth = depth - 1;
            threadData[batchIndex].alpha = alpha;
            threadData[batchIndex].beta = beta;
            threadData[batchIndex].isWhite = nextColor;
            threadData[batchIndex].score = 0;

            if (pthread_create(&threads[batchIndex], NULL, alphaBetaThread,
                               &threadData[batchIndex]) == 0)
            {
                threadCreated[batchIndex] = 1;
            }
            else
            {
                threadData[batchIndex].score = evaluateMoveAtDepth(
                    &threadData[batchIndex].game, src, dst,
                    threadData[batchIndex].depth, alpha, beta,
                    threadData[batchIndex].isWhite);
            }
        }

        for (size_t batchIndex = 0; batchIndex < batchSize; batchIndex++)
        {
            if (threadCreated[batchIndex])
            {
                pthread_join(threads[batchIndex], NULL);
            }

            int val = threadData[batchIndex].score;
            foundMove = 1;
            size_t candidateIndex = batchStart + batchIndex;
            int src = candidates[candidateIndex].src;
            int dst = candidates[candidateIndex].dst;

            if (isWhite == WHITE)
            {
                if (val > best)
                {
                    best = val;
                    if (startPos != NULL)
                    {
                        *startPos = src;
                    }
                    if (destPos != NULL)
                    {
                        *destPos = dst;
                    }
                }
                if (best > alpha)
                {
                    alpha = best;
                }
            }
            else
            {
                if (val < best)
                {
                    best = val;
                    if (startPos != NULL)
                    {
                        *startPos = src;
                    }
                    if (destPos != NULL)
                    {
                        *destPos = dst;
                    }
                }
                if (best < beta)
                {
                    beta = best;
                }
            }
        }
    }

    free(candidates);
    free(threads);
    free(threadData);
    free(threadCreated);

    if (!foundMove)
    {
        if (isInCheck(game, isWhite))
        {
            return (isWhite == WHITE) ? -100000 + depth : 100000 - depth;
        }
        return 0;
    }

    return best;
}
