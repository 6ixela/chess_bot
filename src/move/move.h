#ifndef MOVE_H
#define MOVE_H

#include "game.h"
#include "piece.h"
#include "vector.h"

typedef enum {
    MOVEMENT,
    CAPTURE,
    PROMOTION,
    CASTLE,
    EN_PASSANT,
} MoveType;

typedef struct Move
{
    MoveType moveType;
    unsigned int from;
    unsigned int to;
    Piece piece_captured;
    enum NamePiece promotion_piece;
    unsigned int castling_rook_from;
    unsigned int castling_rook_to;

} Move;

void undoMovement(Game *game, Move* move);
void doMovement(Game *game, Move* move);
void createMove(Game *game, unsigned int src, unsigned int dst, Move *move);

void initMoveStruct(Move *move, unsigned int from, unsigned int to);

Vector *getMoveFromPiece(Game *game, unsigned int src);
Vector *pawnMove(Game *game, unsigned int src);
Vector *kingMove(Game *game, unsigned int src);
Vector *queenMove(Game *game, unsigned int src);
Vector *rookMove(Game *game, unsigned int move);
Vector *bishopMove(Game *game, unsigned int src);
Vector *knightMove(Game *game, unsigned int src);

#endif /* MOVE_H */