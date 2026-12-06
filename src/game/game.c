#include "game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline bool valid_square(int sq64)
{
    return sq64 >= 0 && sq64 < BOARD_SIZE * BOARD_SIZE;
}

static void clearSquareBits(Board *board, int sq64)
{
    if (!valid_square(sq64))
    {
        return;
    }
    U64 mask = ~(1ull << sq64);
    board->WPawn &= mask;
    board->BPawn &= mask;
    board->WKing &= mask;
    board->BKing &= mask;
    board->WQueen &= mask;
    board->BQueen &= mask;
    board->WRook &= mask;
    board->BRook &= mask;
    board->WBishop &= mask;
    board->BBishop &= mask;
    board->WKnight &= mask;
    board->BKnight &= mask;
}

void clearSquare(Game *game, int sq64)
{
    clearSquareBits(&game->bitboard, sq64);
}

void setPieceOnGame(Game *game, int sq64, Piece piece)
{
    if (!valid_square(sq64))
    {
        return;
    }

    clearSquare(game, sq64);
    if (piece.name == EMPTY)
    {
        return;
    }

    U64 bit = 1ull << sq64;
    switch (piece.name)
    {
    case PAWN:
        if (piece.color == WHITE)
        {
            game->bitboard.WPawn |= bit;
        }
        else
        {
            game->bitboard.BPawn |= bit;
        }
        break;
    case ROOK:
        if (piece.color == WHITE)
        {
            game->bitboard.WRook |= bit;
        }
        else
        {
            game->bitboard.BRook |= bit;
        }
        break;
    case BISHOP:
        if (piece.color == WHITE)
        {
            game->bitboard.WBishop |= bit;
        }
        else
        {
            game->bitboard.BBishop |= bit;
        }
        break;
    case KNIGHT:
        if (piece.color == WHITE)
        {
            game->bitboard.WKnight |= bit;
        }
        else
        {
            game->bitboard.BKnight |= bit;
        }
        break;
    case QUEEN:
        if (piece.color == WHITE)
        {
            game->bitboard.WQueen |= bit;
        }
        else
        {
            game->bitboard.BQueen |= bit;
        }
        break;
    case KING:
        if (piece.color == WHITE)
        {
            game->bitboard.WKing |= bit;
        }
        else
        {
            game->bitboard.BKing |= bit;
        }
        break;
    default:
        break;
    }
}

Piece getPieceFromGame(const Game *game, int sq64)
{
    Piece piece = {EMPTY, BLACK, 0};
    if (!valid_square(sq64))
    {
        return piece;
    }

    U64 mask = 1ull << sq64;
    if (game->bitboard.WPawn & mask)
    {
        return (Piece){PAWN, WHITE, 0};
    }
    if (game->bitboard.BPawn & mask)
    {
        return (Piece){PAWN, BLACK, 0};
    }
    if (game->bitboard.WRook & mask)
    {
        return (Piece){ROOK, WHITE, 0};
    }
    if (game->bitboard.BRook & mask)
    {
        return (Piece){ROOK, BLACK, 0};
    }
    if (game->bitboard.WBishop & mask)
    {
        return (Piece){BISHOP, WHITE, 0};
    }
    if (game->bitboard.BBishop & mask)
    {
        return (Piece){BISHOP, BLACK, 0};
    }
    if (game->bitboard.WKnight & mask)
    {
        return (Piece){KNIGHT, WHITE, 0};
    }
    if (game->bitboard.BKnight & mask)
    {
        return (Piece){KNIGHT, BLACK, 0};
    }
    if (game->bitboard.WQueen & mask)
    {
        return (Piece){QUEEN, WHITE, 0};
    }
    if (game->bitboard.BQueen & mask)
    {
        return (Piece){QUEEN, BLACK, 0};
    }
    if (game->bitboard.WKing & mask)
    {
        return (Piece){KING, WHITE, 0};
    }
    if (game->bitboard.BKing & mask)
    {
        return (Piece){KING, BLACK, 0};
    }

    return piece;
}

void FEN_to_game(Game *game, const char *fen)
{
    memset(game, 0, sizeof(Game));
    game->en_passant_target = -1;

    int pos = 0;
    int i = 0;
    while (fen[i] != ' ')
    {
        if (fen[i] == '/')
        {
        }
        else if (fen[i] >= '1' && fen[i] <= '8')
        {
            pos += fen[i] - '0';
        }
        else
        {
            Piece piece = {EMPTY, BLACK, 0};
            setPiece(&piece, fen[i]);
            setPieceOnGame(game, pos, piece);
            pos++;
        }
        i++;
    }
    i++;
    game->turn = (fen[i] == 'w') ? WHITE : BLACK;
    i += 2;
    int j = 0;
    while (fen[i] != ' ')
    {
        game->castling[j++] = fen[i++];
    }
    game->castling[j] = '\0';
    i++;
    if (fen[i] == '-')
    {
        game->en_passant_target = -1;
        i++;
    }
    else
    {
        int file = fen[i++] - 'a';
        int rank = fen[i++] - '1';
        game->en_passant_target = (7 - rank) * 8 + file;
    }
    i++;
    game->halfmove_clock = atoi(&fen[i]);
    while (fen[i] != ' ') i++;
    i++;
    game->fullmove_number = atoi(&fen[i]);
}

bool bothKingsAlive(const Game *game)
{
    return __builtin_popcountll(game->bitboard.WKing) == 1 &&
           __builtin_popcountll(game->bitboard.BKing) == 1;
}

static U64 getOccupied(const Game *game)
{
    U64 white = game->bitboard.WPawn | game->bitboard.WKnight | game->bitboard.WBishop |
                game->bitboard.WRook | game->bitboard.WQueen | game->bitboard.WKing;
    U64 black = game->bitboard.BPawn | game->bitboard.BKnight | game->bitboard.BBishop |
                game->bitboard.BRook | game->bitboard.BQueen | game->bitboard.BKing;
    return white | black;
}

static U64 getWhitePieces(const Game *game)
{
    return game->bitboard.WPawn | game->bitboard.WKnight | game->bitboard.WBishop |
           game->bitboard.WRook | game->bitboard.WQueen | game->bitboard.WKing;
}

static U64 getBlackPieces(const Game *game)
{
    return game->bitboard.BPawn | game->bitboard.BKnight | game->bitboard.BBishop |
           game->bitboard.BRook | game->bitboard.BQueen | game->bitboard.BKing;
}

bool isSquareAttacked(const Game *game, int square, enum COLOR by_color)
{
    if (!valid_square(square))
        return false;

    U64 mask = 1ull << square;
    U64 occupied = getOccupied(game);

    if (by_color == WHITE)
    {
        U64 pawn_attacks = 0;
        U64 pawns = game->bitboard.WPawn;
        pawn_attacks |= (pawns & ~0x0101010101010101ull) >> 9;
        pawn_attacks |= (pawns & ~0x8080808080808080ull) >> 7;
        if (pawn_attacks & mask)
            return true;

        U64 knights = game->bitboard.WKnight;
        static const int knight_offsets[8] = {-17, -15, -10, -6, 6, 10, 15, 17};
        for (int k = 0; k < 8; k++)
        {
            int from = square + knight_offsets[k];
            if (valid_square(from) && (knights & (1ull << from)))
                return true;
        }

        U64 bishops_queens = game->bitboard.WBishop | game->bitboard.WQueen;
        static const int bishop_dirs[4] = {-9, -7, 7, 9};
        for (int d = 0; d < 4; d++)
        {
            int dir = bishop_dirs[d];
            for (int s = square + dir; valid_square(s); s += dir)
            {
                U64 sm = 1ull << s;
                if (occupied & sm)
                {
                    if (bishops_queens & sm)
                        return true;
                    break;
                }
            }
        }

        U64 rooks_queens = game->bitboard.WRook | game->bitboard.WQueen;
        static const int rook_dirs[4] = {-8, -1, 1, 8};
        for (int d = 0; d < 4; d++)
        {
            int dir = rook_dirs[d];
            for (int s = square + dir; valid_square(s); s += dir)
            {
                U64 sm = 1ull << s;
                if (occupied & sm)
                {
                    if (rooks_queens & sm)
                        return true;
                    break;
                }
            }
        }

        U64 king = game->bitboard.WKing;
        static const int king_offsets[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
        for (int k = 0; k < 8; k++)
        {
            int from = square + king_offsets[k];
            if (valid_square(from) && (king & (1ull << from)))
                return true;
        }
    }
    else
    {
        U64 pawn_attacks = 0;
        U64 pawns = game->bitboard.BPawn;
        pawn_attacks |= (pawns & ~0x8080808080808080ull) << 7;
        pawn_attacks |= (pawns & ~0x0101010101010101ull) << 9;
        if (pawn_attacks & mask)
            return true;

        U64 knights = game->bitboard.BKnight;
        static const int knight_offsets[8] = {-17, -15, -10, -6, 6, 10, 15, 17};
        for (int k = 0; k < 8; k++)
        {
            int from = square + knight_offsets[k];
            if (valid_square(from) && (knights & (1ull << from)))
                return true;
        }

        U64 bishops_queens = game->bitboard.BBishop | game->bitboard.BQueen;
        static const int bishop_dirs[4] = {-9, -7, 7, 9};
        for (int d = 0; d < 4; d++)
        {
            int dir = bishop_dirs[d];
            for (int s = square + dir; valid_square(s); s += dir)
            {
                U64 sm = 1ull << s;
                if (occupied & sm)
                {
                    if (bishops_queens & sm)
                        return true;
                    break;
                }
            }
        }

        U64 rooks_queens = game->bitboard.BRook | game->bitboard.BQueen;
        static const int rook_dirs[4] = {-8, -1, 1, 8};
        for (int d = 0; d < 4; d++)
        {
            int dir = rook_dirs[d];
            for (int s = square + dir; valid_square(s); s += dir)
            {
                U64 sm = 1ull << s;
                if (occupied & sm)
                {
                    if (rooks_queens & sm)
                        return true;
                    break;
                }
            }
        }

        U64 king = game->bitboard.BKing;
        static const int king_offsets[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
        for (int k = 0; k < 8; k++)
        {
            int from = square + king_offsets[k];
            if (valid_square(from) && (king & (1ull << from)))
                return true;
        }
    }

    return false;
}

bool isInCheck(const Game *game, enum COLOR color)
{
    U64 king_bb = (color == WHITE) ? game->bitboard.WKing : game->bitboard.BKing;
    int king_sq = __builtin_ctzll(king_bb);
    return isSquareAttacked(game, king_sq, (color == WHITE) ? BLACK : WHITE);
}
