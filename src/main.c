#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "bot.h"
#include "display.h"
#include "game.h"
#include "move.h"

int main(void)
{
    Game game;
    FEN_to_game(&game,
                "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Move move;

    printf("Starting game...\n");
    fflush(stdout);

    while (bothKingsAlive(&game))
    {
        printf("Displaying board...\n");
        fflush(stdout);
        displayMove(&game, NULL, UINT_MAX);
        int src = -1;
        int dst = -1;
        if (game.turn == WHITE)
        {
            char input[10];
            printf("Enter your move (src-dst): ");
            fflush(stdout);
            if (scanf("%s", input) != 1)
            {
                printf("Invalid input.\n");
                while (getchar() != '\n');
                continue;
            }
            if (strlen(input) != 5 || input[2] != '-')
            {
                printf("Invalid input.\n");
                while (getchar() != '\n');
                continue;
            }
            src = (input[0] - 'a') + (BOARD_SIZE - (input[1] - '0')) * BOARD_SIZE;
            dst = (input[3] - 'a') + (BOARD_SIZE - (input[4] - '0')) * BOARD_SIZE;
            printf("src: %d, dst: %d\n", src, dst);
            Vector *vector = getMoveFromPiece(&game, src);
            if (!vector)
            {
                printf("No valid moves for the selected piece.\n");
                continue;
            }
            int found = 0;
            for (size_t i = 0; i < vector->size; i++)
            {
                if (vector->data[i] == dst)
                {
                    found = 1;
                    break;
                }
            }
            free_vector(vector);
            if (!found)
            {
                printf("Invalid move for the selected piece.\n");
                continue;
            }
        }
        else
        {
            int depth = 7;
            printf("AI thinking (depth %d)...\n", depth);
            fflush(stdout);
            alphaBeta(&game, depth, INT_MIN, INT_MAX, game.turn, &src, &dst, 1);
            printf("AI move: src=%d, dst=%d\n", src, dst);
            fflush(stdout);
            if (src < 0 || dst < 0)
            {
                break;
            }
        }
        createMove(&game, src, dst, &move);
        doMovement(&game, &move);
        game.turn = (game.turn == WHITE) ? BLACK : WHITE;
    }
    displayMove(&game, NULL, 4);
    return 0;
}