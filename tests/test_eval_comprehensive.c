#include <criterion/criterion.h>

#include "game.h"
#include "bot.h"

/* Helper to evaluate a FEN position */
static int eval_fen(const char* fen) {
    Game game;
    FEN_to_game(&game, fen);
    return evalBoard(&game);
}

/* Basic material evaluation tests */
Test(eval, starting_position_zero) {
    int eval = eval_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    cr_assert_eq(eval, 0, "Starting position should evaluate to 0, got %d", eval);
}

Test(eval, white_pawn_value) {
    int eval = eval_fen("P7/8/8/8/8/8/8/8 w - - 0 1");
    /* White pawn on a8 (promotion rank) - center bonus for a8 (square 56) is 0 */
    /* Base value 10 + center bonus 0 = 10 */
    cr_assert_eq(eval, 10, "White pawn should be worth 10, got %d", eval);
}

Test(eval, white_pawn_center_bonus) {
    /* White pawn on e4 (square 28) - center bonus should be 3 */
    int eval = eval_fen("8/8/8/3P4/8/8/8/8 w - - 0 1");
    /* Base 10 + center bonus 3 = 13 */
    cr_assert_eq(eval, 13, "White pawn on e4 should be worth 13, got %d", eval);
}

Test(eval, black_pawn_negative) {
    int eval = eval_fen("8/8/8/8/8/8/8/p7 w - - 0 1");
    /* Black pawn on a1 (square 0) - center bonus 0 */
    cr_assert_eq(eval, -10, "Black pawn should be worth -10, got %d", eval);
}

Test(eval, white_knight_value) {
    int eval = eval_fen("N7/8/8/8/8/8/8/8 w - - 0 1");
    /* White knight on a8 (square 56) - center bonus 0, base 30 */
    cr_assert_eq(eval, 30, "White knight should be worth 30, got %d", eval);
}

Test(eval, white_knight_center) {
    /* White knight on e4 (square 28) - center bonus 3 */
    int eval = eval_fen("8/8/8/3N4/8/8/8/8 w - - 0 1");
    cr_assert_eq(eval, 33, "White knight on e4 should be worth 33, got %d", eval);
}

Test(eval, white_bishop_value) {
    int eval = eval_fen("B7/8/8/8/8/8/8/8 w - - 0 1");
    cr_assert_eq(eval, 30, "White bishop should be worth 30, got %d", eval);
}

Test(eval, white_rook_value) {
    int eval = eval_fen("R7/8/8/8/8/8/8/8 w - - 0 1");
    cr_assert_eq(eval, 50, "White rook should be worth 50, got %d", eval);
}

Test(eval, white_queen_value) {
    int eval = eval_fen("Q7/8/8/8/8/8/8/8 w - - 0 1");
    cr_assert_eq(eval, 200, "White queen should be worth 200, got %d", eval);
}

Test(eval, white_king_value) {
    int eval = eval_fen("K7/8/8/8/8/8/8/8 w - - 0 1");
    /* King value is 10000, NO center bonus in current implementation */
    cr_assert_eq(eval, 10000, "White king should be worth 10000, got %d", eval);
}

Test(eval, black_piece_negative) {
    int eval = eval_fen("r7/8/8/8/8/8/8/8 w - - 0 1");
    cr_assert_eq(eval, -50, "Black rook should be worth -50, got %d", eval);
}

Test(eval, multiple_pieces_additive) {
    /* White: rook (50) + knight (30) = 80; Black: bishop (-30) = -30; Total = 50 */
    int eval = eval_fen("RN6/8/8/8/8/8/8/b7 w - - 0 1");
    cr_assert_eq(eval, 50, "Multiple pieces should add up, got %d", eval);
}

/* Center bonus tests for different squares */
Test(eval, center_bonus_tier1) {
    /* Squares with bonus 1: b2 (9), g2 (14), b7 (49), g7 (54), etc. */
    /* White pawn on b2 (square 9) - bonus 1 */
    int eval = eval_fen("8/8/8/8/8/8/1P6/8 w - - 0 1");
    cr_assert_eq(eval, 11, "Pawn on b2 should have bonus 1, got %d", eval);
}

Test(eval, center_bonus_tier2) {
    /* Squares with bonus 2: c2 (10), f2 (13), c7 (50), f7 (53), etc. */
    /* White pawn on c3 (square 18) - bonus 2 */
    int eval = eval_fen("8/8/8/8/8/2P5/8/8 w - - 0 1");
    cr_assert_eq(eval, 12, "Pawn on c3 should have bonus 2, got %d", eval);
}

Test(eval, center_bonus_tier3) {
    /* Squares with bonus 3: d2 (11), e2 (12), d7 (51), e7 (52), c3 (18), f3 (21), c6 (42), f6 (45), d4 (27), e4 (28), d5 (35), e5 (36) */
    /* White pawn on e4 (square 28) - bonus 3 */
    int eval = eval_fen("8/8/8/3P4/8/8/8/8 w - - 0 1");
    cr_assert_eq(eval, 13, "Pawn on e4 should have bonus 3, got %d", eval);
}

Test(eval, center_bonus_max) {
    /* Center 4 squares (d4, e4, d5, e5) have bonus 3 */
    /* White pawns on d4 (27) and e4 (28) */
    int eval = eval_fen("8/8/8/3PP3/8/8/8/8 w - - 0 1");
    cr_assert_eq(eval, 26, "Two pawns on center should be 26, got %d", eval);
}

/* Note: Current eval uses same CENTER_BONUS for both colors (white perspective).
 * This means black pieces on their "good" squares get same bonus as white on white's good squares.
 * This is a known asymmetry - black pawn on e5 (square 36) gets bonus 3, same as white on e4. */

Test(eval, turn_independence) {
    int eval_white = eval_fen("8/8/8/3P4/8/8/8/8 w - - 0 1");
    int eval_black = eval_fen("8/8/8/3P4/8/8/8/8 b - - 0 1");
    cr_assert_eq(eval_white, eval_black, "Evaluation should not depend on turn: %d vs %d", eval_white, eval_black);
}

Test(eval, castling_no_effect) {
    int eval1 = eval_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    int eval2 = eval_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w - - - 0 1");
    cr_assert_eq(eval1, eval2, "Castling rights should not affect static evaluation: %d vs %d", eval1, eval2);
}

Test(eval, en_passant_no_effect) {
    int eval1 = eval_fen("8/8/3p4/4P3/8/8/8/8 w - d6 0 1");
    int eval2 = eval_fen("8/8/3p4/4P3/8/8/8/8 w - - 0 1");
    cr_assert_eq(eval1, eval2, "En passant target should not affect static evaluation: %d vs %d", eval1, eval2);
}

/* Test full position - white up a pawn (black missing d-pawn, no extra pawns) */
Test(eval, white_up_pawn) {
    /* Starting position minus black d-pawn (on d7 = square 51) */
    /* FEN: rank 7 (48-55): ppp1pppp -> a7,b7,c7, e7,f7,g7,h7 (missing d7=51) */
    int eval = eval_fen("rnbqkbnr/ppp1pppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    /* White 8 pawns: base 80 + center bonus (rank 1: 0,1,1,1,1,1,1,0 = 6) = 86
       Black 7 pawns: base 70 + center bonus (rank 6: 0,1,1,1,1,1,0 = 5, missing d7 bonus 1) = 75
       Other pieces cancel. Net = 11 */
    cr_assert_gt(eval, 0, "White should be better when up a pawn, got %d", eval);
    cr_assert_eq(eval, 11, "Expected 11, got %d", eval);
}

/* Test full position - black up a knight */
Test(eval, black_up_knight) {
    /* Starting position plus black knight on e4 (square 28) */
    int eval = eval_fen("rnbqkbnr/pppppppp/8/8/3n4/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    cr_assert_lt(eval, 0, "Black should be better when up a knight, got %d", eval);
}

/* Edge case: empty board except kings */
Test(eval, kings_only) {
    int eval = eval_fen("8/8/8/3k4/8/8/8/3K4 w - - 0 1");
    cr_assert_eq(eval, 0, "Kings only should be 0, got %d", eval);
}

/* Test all piece types present */
Test(eval, all_pieces) {
    int eval = eval_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    cr_assert_eq(eval, 0, "Full starting position should be 0, got %d", eval);
}

/* Test center control - white pawns on d4, e4 vs black on d5, e5 */
Test(eval, center_control) {
    /* White pawns on d4 (27), e4 (28) - bonus 3 each = 26
       Black pawns on d5 (35), e5 (36) - bonus 3 each = -26
       Total = 0 */
    int eval = eval_fen("8/8/8/3pp3/3PP3/8/8/8 w - - 0 1");
    cr_assert_eq(eval, 0, "Symmetric center pawns should be 0, got %d", eval);
}

/* Test piece values match constants in bot.c */
Test(eval, piece_values_match_constants) {
    /* Pawn = 10, Knight = 30, Bishop = 30, Rook = 50, Queen = 200, King = 10000 */
    cr_assert_eq(eval_fen("P7/8/8/8/8/8/8/8 w - - 0 1"), 10);   // Pawn on a8
    cr_assert_eq(eval_fen("N7/8/8/8/8/8/8/8 w - - 0 1"), 30);   // Knight
    cr_assert_eq(eval_fen("B7/8/8/8/8/8/8/8 w - - 0 1"), 30);   // Bishop
    cr_assert_eq(eval_fen("R7/8/8/8/8/8/8/8 w - - 0 1"), 50);   // Rook
    cr_assert_eq(eval_fen("Q7/8/8/8/8/8/8/8 w - - 0 1"), 200);  // Queen
    cr_assert_eq(eval_fen("K7/8/8/8/8/8/8/8 w - - 0 1"), 10000); // King
}

/* Test black piece values (negative) */
Test(eval, black_piece_values) {
    cr_assert_eq(eval_fen("p7/8/8/8/8/8/8/8 w - - 0 1"), -10);   // Pawn
    cr_assert_eq(eval_fen("n7/8/8/8/8/8/8/8 w - - 0 1"), -30);   // Knight
    cr_assert_eq(eval_fen("b7/8/8/8/8/8/8/8 w - - 0 1"), -30);   // Bishop
    cr_assert_eq(eval_fen("r7/8/8/8/8/8/8/8 w - - 0 1"), -50);   // Rook
    cr_assert_eq(eval_fen("q7/8/8/8/8/8/8/8 w - - 0 1"), -200);  // Queen
    cr_assert_eq(eval_fen("k7/8/8/8/8/8/8/8 w - - 0 1"), -10000); // King
}