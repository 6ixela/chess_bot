#ifndef GAME_H
#define GAME_H

#include "bitBoard.h"
#include "piece.h"

#define BOARD_SIZE 8

typedef struct
{
    Board bitboard;
    enum COLOR turn;
    char castling[5];
    int en_passant_target;
    int halfmove_clock;
    int fullmove_number;
} Game;

void FEN_to_game(Game *game, const char *fen);
bool bothKingsAlive(const Game *game);
bool isInCheck(const Game *game, enum COLOR color);

Piece getPieceFromGame(const Game *game, int sq64);
void setPieceOnGame(Game *game, int sq64, Piece piece);
void clearSquare(Game *game, int sq64);
bool isSquareAttacked(const Game *game, int square, enum COLOR by_color);

#endif /* !GAME_H */