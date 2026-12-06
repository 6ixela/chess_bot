#include "bitBoard.h"

#include <stdio.h>
#include <string.h>

static inline void set_piece(Board *board, int square, char piece)
{
    U64 bit = 1ull << square;
    switch (piece)
    {
    case 'k': board->BKing  |= bit; break;
    case 'K': board->WKing  |= bit; break;
    case 'q': board->BQueen |= bit; break;
    case 'Q': board->WQueen |= bit; break;
    case 'r': board->BRook  |= bit; break;
    case 'R': board->WRook  |= bit; break;
    case 'b': board->BBishop|= bit; break;
    case 'B': board->WBishop|= bit; break;
    case 'n': board->BKnight|= bit; break;
    case 'N': board->WKnight|= bit; break;
    case 'p': board->BPawn  |= bit; break;
    case 'P': board->WPawn  |= bit; break;
    }
}

err createBoard(char *fen, Board *board)
{
    memset(board, 0, sizeof(Board));
    if (fen == NULL)
    {
        fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR";
    }

    int square = 0;
    for (size_t i = 0; fen[i] && fen[i] != ' '; i++)
    {
        char c = fen[i];
        if (c == '/')
        {
            continue;
        }
        if (c >= '1' && c <= '8')
        {
            square += c - '0';
        }
        else
        {
            if (square >= 64)
            {
                return -1;
            }
            set_piece(board, square, c);
            square++;
        }
    }

    return (square == 64) ? 0 : -1;
}

static void printBoard(char board[])
{
    for (size_t i = 0; i < 8; i++)
    {
        for (size_t j = 0; j < 8; j++)
        {
            printf("%c ", board[i * 8 + j]);
        }
        printf("\n");
    }
    
}

static void putPieceIntoBoard(U64 bitBoardPiece, char board[], char piece)
{
    for (int i = 63; i >= 0; i--)
    {
        if ((bitBoardPiece >> i) & 1)
        {
            board[i] = piece;
        }
    }
}

void printBitBoard(Board *bitBoard)
{
    char board[64] = {0};

    putPieceIntoBoard(bitBoard->BBishop, board, 'b');
    putPieceIntoBoard(bitBoard->BKing, board, 'k');
    putPieceIntoBoard(bitBoard->BKnight, board, 'n');
    putPieceIntoBoard(bitBoard->BPawn, board, 'p');
    putPieceIntoBoard(bitBoard->BQueen, board, 'q');
    putPieceIntoBoard(bitBoard->BRook, board, 'r');
    putPieceIntoBoard(bitBoard->WBishop, board, 'B');
    putPieceIntoBoard(bitBoard->WKing, board, 'K');
    putPieceIntoBoard(bitBoard->WKnight, board, 'N');
    putPieceIntoBoard(bitBoard->WPawn, board, 'P');
    putPieceIntoBoard(bitBoard->WQueen, board, 'Q');
    putPieceIntoBoard(bitBoard->WRook, board, 'R');
    printBoard(board);
}

void set_bit(U64 *bb, int i)
{
    *bb |= 1ull << i;
}

void clear_bit(U64 *bb, int i)
{
    *bb &= ~(1ull << i);
}

U64 get_bit(U64 *bb, int i)
{
    return *bb & (1ull << i);
}