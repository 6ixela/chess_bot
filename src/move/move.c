#include "piece.h"
#include "move.h"
#include "bitBoard.h"
#include "game.h"
#include "vector.h"

int board64[64] = { 21, 22, 23, 24, 25, 26, 27, 28,
                    31, 32, 33, 34, 35, 36, 37, 38,
                    41, 42, 43, 44, 45, 46, 47, 48,
                    51, 52, 53, 54, 55, 56, 57, 58,
                    61, 62, 63, 64, 65, 66, 67, 68,
                    71, 72, 73, 74, 75, 76, 77, 78,
                    81, 82, 83, 84, 85, 86, 87, 88,
                    91, 92, 93, 94, 95, 96, 97, 98 };

int board120[120] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                      -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                      -1, 0,  1,  2,  3,  4,  5,  6, 7,  -1,
                      -1, 8,  9,  10, 11, 12, 13, 14, 15, -1,
                      -1, 16, 17, 18, 19, 20, 21, 22, 23, -1,
                      -1, 24, 25, 26, 27, 28, 29, 30, 31, -1,
                      -1, 32, 33, 34, 35, 36, 37, 38, 39, -1,
                      -1, 40, 41, 42, 43, 44, 45, 46, 47, -1,
                      -1, 48, 49, 50, 51, 52, 53, 54, 55, -1,
                      -1, 56, 57, 58, 59, 60, 61, 62, 63, -1,
                      -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                      -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

static inline bool isKingStartSquare(enum COLOR color, int src)
{
    return (color == WHITE && src == 60) || (color == BLACK && src == 4);
}

static inline bool isRookStartSquare(enum COLOR color, int src)
{
    if (color == WHITE)
        return src == 56 || src == 63;
    return src == 0 || src == 7;
}

static inline bool canCastle(const Game *game, enum COLOR color, bool kingside)
{
    const char *castling = game->castling;
    char king_char = (color == WHITE) ? 'K' : 'k';
    char queen_char = (color == WHITE) ? 'Q' : 'q';
    char needed = kingside ? king_char : queen_char;

    for (int i = 0; castling[i]; i++)
    {
        if (castling[i] == needed)
            return true;
    }
    return false;
}

static inline bool squaresBetweenClear(const Game *game, int from, int to)
{
    int step = (to > from) ? 1 : -1;
    for (int sq = from + step; sq != to; sq += step)
    {
        if (getPieceFromGame(game, sq).name != EMPTY)
            return false;
    }
    return true;
}

void initMoveStruct(Move *move, unsigned int from, unsigned int to)
{
    Piece piece = {EMPTY, BLACK, 0};
    move->piece_captured = piece;
    move->from = from;
    move->to = to;
    move->promotion_piece = EMPTY;
    move->castling_rook_from = 0;
    move->castling_rook_to = 0;
}

void doMovement(Game *game, Move* move)
{
    Piece piece = getPieceFromGame(game, move->from);
    Piece target = getPieceFromGame(game, move->to);

    move->piece_captured = (Piece){EMPTY, BLACK, 0};

    if (move->moveType == EN_PASSANT)
    {
        int captured_pawn_square = (piece.color == WHITE) ? move->to + 8 : move->to - 8;
        Piece captured = getPieceFromGame(game, captured_pawn_square);
        move->piece_captured = captured;
        clearSquare(game, captured_pawn_square);
    }
    else if (target.name != EMPTY && target.color != piece.color)
    {
        move->piece_captured = target;
    }

    if (move->moveType == CASTLE)
    {
        clearSquare(game, move->castling_rook_from);
        setPieceOnGame(game, move->castling_rook_to,
                       (Piece){ROOK, piece.color, 50});
    }

    clearSquare(game, move->from);

    if (move->moveType == PROMOTION)
    {
        Piece promoted = {move->promotion_piece, piece.color, 0};
        switch (move->promotion_piece)
        {
            case QUEEN: promoted.value = 200; break;
            case ROOK: promoted.value = 50; break;
            case BISHOP: promoted.value = 30; break;
            case KNIGHT: promoted.value = 30; break;
            default: promoted.value = 0; break;
        }
        setPieceOnGame(game, move->to, promoted);
    }
    else
    {
        setPieceOnGame(game, move->to, piece);
    }

    if (piece.name == KING)
    {
        if (piece.color == WHITE)
            game->castling[0] = game->castling[1] = 0;
        else
            game->castling[2] = game->castling[3] = 0;
    }
    else if (piece.name == ROOK)
    {
        if (piece.color == WHITE)
        {
            if (move->from == 56) game->castling[1] = 0;
            if (move->from == 63) game->castling[0] = 0;
        }
        else
        {
            if (move->from == 0) game->castling[3] = 0;
            if (move->from == 7) game->castling[2] = 0;
        }
    }

    if (piece.name == PAWN && abs((int)move->to - (int)move->from) == 16)
    {
        int target = (move->from + move->to) / 2;
        game->en_passant_target = target;
    }
    else
    {
        game->en_passant_target = -1;
    }
}

void createMove(Game *game, unsigned int src, unsigned int dst, Move *move)
{
    initMoveStruct(move, src, dst);
    Piece pieceSrc = getPieceFromGame(game, src);
    Piece pieceDst = getPieceFromGame(game, dst);

    if (pieceSrc.name == PAWN)
    {
        if ((pieceSrc.color == WHITE && dst < 8) ||
            (pieceSrc.color == BLACK && dst >= 56))
        {
            move->moveType = PROMOTION;
            move->promotion_piece = QUEEN;
            return;
        }

        if (game->en_passant_target != -1 && dst == (unsigned int)game->en_passant_target)
        {
            move->moveType = EN_PASSANT;
            return;
        }
    }

    if (pieceSrc.name == KING && abs((int)dst - (int)src) == 2)
    {
        bool kingside = dst > src;
        if (canCastle(game, pieceSrc.color, kingside))
        {
            int rook_from = kingside ? (pieceSrc.color == WHITE ? 63 : 7) : (pieceSrc.color == WHITE ? 56 : 0);
            int rook_to = kingside ? (pieceSrc.color == WHITE ? 61 : 5) : (pieceSrc.color == WHITE ? 59 : 3);

            if (squaresBetweenClear(game, src, rook_from) &&
                squaresBetweenClear(game, src, dst))
            {
                move->moveType = CASTLE;
                move->castling_rook_from = rook_from;
                move->castling_rook_to = rook_to;
                return;
            }
        }
    }

    if (pieceDst.name == EMPTY)
    {
        move->moveType = MOVEMENT;
    }
    else if (pieceDst.color != pieceSrc.color)
    {
        move->moveType = CAPTURE;
    }
    else
    {
        move->moveType = MOVEMENT;
    }
}

void undoMovement(Game *game, Move* move)
{
    Piece movedPiece = getPieceFromGame(game, move->to);

    if (move->moveType == PROMOTION)
    {
        movedPiece = (Piece){PAWN, movedPiece.color, 10};
    }

    clearSquare(game, move->to);
    clearSquare(game, move->from);
    setPieceOnGame(game, move->from, movedPiece);

    if (move->moveType == CASTLE)
    {
        clearSquare(game, move->castling_rook_to);
        setPieceOnGame(game, move->castling_rook_from,
                       (Piece){ROOK, movedPiece.color, 50});
    }

    if (move->moveType == EN_PASSANT)
    {
        int captured_pawn_square = (movedPiece.color == WHITE) ? move->to + 8 : move->to - 8;
        setPieceOnGame(game, captured_pawn_square, move->piece_captured);
    }
    else
    {
        setPieceOnGame(game, move->to, move->piece_captured);
    }
}

Vector *getMoveFromPiece(Game *game, unsigned int src)
{
    switch (getPieceFromGame(game, src).name)
    {
    case PAWN:
        return pawnMove(game, src);
    case ROOK:
        return rookMove(game, src);
    case BISHOP:
        return bishopMove(game, src);
    case KING:
        return kingMove(game, src);
    case QUEEN:
        return queenMove(game, src);
    case KNIGHT:
        return knightMove(game, src);
    default:
        return NULL;
    }
}

static int isPushable(int moveBoard120, const Game *game, const Piece *pieceFrom)
{
    if (moveBoard120 == -1)
        return 0;

    Piece pieceDst = getPieceFromGame(game, moveBoard120);
    if (pieceDst.name != EMPTY && pieceFrom->color == pieceDst.color)
        return 0;
    if (pieceDst.name != EMPTY && pieceFrom->color != pieceDst.color)
        return 2;

    return 1;
}

Vector* pawnMove(Game *game, unsigned int src)
{
    const int pawnPossibleMove[] = { 10, 20 };
    const int pawnPossibleAttack[] = { 9, 11 };
    Piece pieceFrom = getPieceFromGame(game, src);
    Vector *vector = init_vector(6);
    int color = pieceFrom.color == WHITE ? -1 : 1;
    int moveBoard64 = board64[src] + (pawnPossibleMove[0] * color);
    int moveBoard120 = board120[moveBoard64];

    if (isPushable(moveBoard120, game, &pieceFrom) == 1)
    {
        push_back(vector, moveBoard120);
    }

    int pawnPosition = board64[src];
    bool atStartRank = (pieceFrom.color == WHITE && pawnPosition / 10 == 8) ||
                       (pieceFrom.color == BLACK && pawnPosition / 10 == 3);

    if (atStartRank)
    {
        int intermediateBoard64 = board64[src] + (pawnPossibleMove[0] * color);
        int intermediateBoard120 = board120[intermediateBoard64];
        moveBoard64 = board64[src] + (pawnPossibleMove[1] * color);
        moveBoard120 = board120[moveBoard64];

        if (isPushable(intermediateBoard120, game, &pieceFrom) == 1 &&
            isPushable(moveBoard120, game, &pieceFrom) == 1)
        {
            push_back(vector, moveBoard120);
        }
    }

    for (int i = 0; i < 2; i++)
    {
        int moveBoard64 = board64[src] + (pawnPossibleAttack[i] * color);
        int moveBoard120 = board120[moveBoard64];
        if (isPushable(moveBoard120, game, &pieceFrom) == 2)
        {
            push_back(vector, moveBoard120);
        }
    }

    if (game->en_passant_target != -1)
    {
        int ep_square = game->en_passant_target;
        int ep_board64 = board64[ep_square];
        int src_board64 = board64[src];

        int diff = ep_board64 - src_board64;
        if ((color == -1 && (diff == -9 || diff == -11)) ||
            (color == 1 && (diff == 9 || diff == 11)))
        {
            push_back(vector, ep_square);
        }
    }

    return vector;
}

Vector* kingMove(Game *game, unsigned int src)
{
    const size_t LEN_POSSIBLE_MOVE_KING = 8;
    const int kingPossibleMove[] = { 1, 9, 10, 11, -1, -9, -10, -11 };
    Vector *vector = init_vector(10);
    if (!vector)
        return NULL;
    Piece pieceFrom = getPieceFromGame(game, src);

    for (size_t i = 0; i < LEN_POSSIBLE_MOVE_KING; i++)
    {
        int moveBoard64 = board64[src] + kingPossibleMove[i];
        int moveBoard120 = board120[moveBoard64];
        if (isPushable(moveBoard120, game, &pieceFrom))
        {
            push_back(vector, moveBoard120);
        }
    }

    if (isKingStartSquare(pieceFrom.color, src))
    {
        bool kingside = canCastle(game, pieceFrom.color, true);
        bool queenside = canCastle(game, pieceFrom.color, false);

        if (kingside)
        {
            int rook_square = pieceFrom.color == WHITE ? 63 : 7;
            if (squaresBetweenClear(game, src, rook_square))
            {
                int king_dest = pieceFrom.color == WHITE ? 62 : 6;
                if (!isSquareAttacked(game, src, pieceFrom.color == WHITE ? BLACK : WHITE) &&
                    !isSquareAttacked(game, king_dest, pieceFrom.color == WHITE ? BLACK : WHITE))
                {
                    push_back(vector, king_dest);
                }
            }
        }

        if (queenside)
        {
            int rook_square = pieceFrom.color == WHITE ? 56 : 0;
            if (squaresBetweenClear(game, rook_square, src))
            {
                int king_dest = pieceFrom.color == WHITE ? 58 : 2;
                if (!isSquareAttacked(game, src, pieceFrom.color == WHITE ? BLACK : WHITE) &&
                    !isSquareAttacked(game, king_dest, pieceFrom.color == WHITE ? BLACK : WHITE))
                {
                    push_back(vector, king_dest);
                }
            }
        }
    }

    return vector;
}

Vector* rookMove(Game *game, unsigned int src)
{
    const int rookPossibleMove[] = { 1, 10, -1, -10 };
    Vector *vector = init_vector(8);
    if (!vector)
        return NULL;
    Piece pieceFrom = getPieceFromGame(game, src);

    int i = 1;
    unsigned char noMorePossibleMove = 0x0f;
    while (noMorePossibleMove)
    {
        unsigned char tmp = 0x01;
        for (size_t j = 0; j < 4; j++)
        {
            if (noMorePossibleMove & tmp)
            {
                int moveBoard64 = board64[src] + (rookPossibleMove[j] * i);
                int moveBoard120 = board120[moveBoard64];
                int pieceFront;
                if (!(pieceFront = isPushable(moveBoard120, game, &pieceFrom)))
                {
                    noMorePossibleMove -= tmp;
                }
                else
                {
                    if (pieceFront == 2)
                    {
                        noMorePossibleMove -= tmp;
                    }
                    push_back(vector, moveBoard120);
                }
            }
            tmp = tmp << 1;
        }
        i++;
    }
    return vector;
}

Vector* bishopMove(Game *game, unsigned int src)
{
    const int bishopPossibleMove[] = { 9, 11, -9, -11 };
    Vector *vector = init_vector(8);
    if (!vector)
        return NULL;
    Piece pieceFrom = getPieceFromGame(game, src);

    int i = 1;
    unsigned char noMorePossibleMove = 0x0f;
    while (noMorePossibleMove)
    {
        unsigned char tmp = 0x01;
        for (size_t j = 0; j < 4; j++)
        {
            if (noMorePossibleMove & tmp)
            {
                int moveBoard64 = board64[src] + (bishopPossibleMove[j] * i);
                int moveBoard120 = board120[moveBoard64];
                int pieceFront;
                if (!(pieceFront = isPushable(moveBoard120, game, &pieceFrom)))
                {
                    noMorePossibleMove -= tmp;
                }
                else
                {
                    if (pieceFront == 2)
                    {
                        noMorePossibleMove -= tmp;
                    }
                    push_back(vector, moveBoard120);
                }
            }
            tmp = tmp << 1;
        }
        i++;
    }
    return vector;
}

Vector* knightMove(Game *game, unsigned int src)
{
    const int knightPossibleMove[] = { 12, 21, 19, 8, -12, -21, -19, -8 };
    const size_t LEN_POSSIBLE_MOVE_KNIGHT = 8;
    Vector *vector = init_vector(8);
    if (!vector)
        return NULL;
    Piece pieceFrom = getPieceFromGame(game, src);

    for (size_t i = 0; i < LEN_POSSIBLE_MOVE_KNIGHT; i++)
    {
        int moveBoard64 = board64[src] + knightPossibleMove[i];
        int moveBoard120 = board120[moveBoard64];
        if (isPushable(moveBoard120, game, &pieceFrom))
        {
            push_back(vector, moveBoard120);
        }
    }
    return vector;
}

Vector* queenMove(Game *game, unsigned int src)
{
    Vector *vec = concat_vectors(bishopMove(game, src), rookMove(game, src));
    return vec;
}

static void generateAllMoves(const Game *game, enum COLOR color, Vector *moves)
{
    for (int sq = 0; sq < 64; sq++)
    {
        Piece piece = getPieceFromGame(game, sq);
        if (piece.name == EMPTY || piece.color != color)
            continue;

        Vector *piece_moves = getMoveFromPiece((Game *)game, sq);
        if (piece_moves)
        {
            for (size_t i = 0; i < piece_moves->size; i++)
            {
                push_back(moves, sq * 64 + piece_moves->data[i]);
            }
            free_vector(piece_moves);
        }
    }
}
