#include <criterion/criterion.h>

#include "move.h"
#include "game.h"

/* Square mapping (0-63): a8=0, b8=1, ..., h8=7, a7=8, ..., h1=63 */
/* FEN ranks: 8 (top) -> squares 0-7, 7 -> 8-15, 6 -> 16-23, 5 -> 24-31, */
/*            4 -> 32-39, 3 -> 40-47, 2 -> 48-55, 1 (bottom) -> 56-63 */
/* White moves UP (toward rank 8): decreasing square index (48->40->32...) */
/* Black moves DOWN (toward rank 1): increasing square index (8->16->24...) */

/* Helper to create a game from FEN and get moves for a square */
static Vector* get_pawn_moves_from_fen(const char* fen, unsigned int src) {
    Game game;
    FEN_to_game(&game, fen);
    return getMoveFromPiece(&game, src);
}

/* Helper to check if a move exists in the vector */
static bool has_move(Vector* vec, int dst) {
    if (!vec) return false;
    for (size_t i = 0; i < vec->size; i++) {
        if (vec->data[i] == dst) return true;
    }
    return false;
}

/* ===== BASIC MOVES FROM STARTING POSITION ===== */

/* Test white pawn single push from starting position (a2 = square 48) */
Test(pawn_move, white_pawn_single_push_start) {
    /* White pawn at a2 (square 48) - from starting position */
    Game game;
    FEN_to_game(&game, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Vector* moves = getMoveFromPiece(&game, 48);
    cr_assert_not_null(moves);
    /* White pawn at a2 can move to a3 (square 40) and a4 (square 32) */
    cr_assert(has_move(moves, 40), "White pawn should move to a3");
    cr_assert(has_move(moves, 32), "White pawn should move to a4 (double push)");
    cr_assert_eq(moves->size, 2, "Expected 2 moves, got %zu", moves->size);
    free_vector(moves);
}

/* Test black pawn single push from starting position (a7 = square 8) */
Test(pawn_move, black_pawn_single_push_start) {
    /* Black pawn at a7 (square 8) - from starting position */
    Game game;
    FEN_to_game(&game, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Vector* moves = getMoveFromPiece(&game, 8);
    cr_assert_not_null(moves);
    /* Black pawn at a7 can move to a6 (square 16) and a5 (square 24) */
    cr_assert(has_move(moves, 16), "Black pawn should move to a6");
    cr_assert(has_move(moves, 24), "Black pawn should move to a5 (double push)");
    cr_assert_eq(moves->size, 2, "Expected 2 moves, got %zu", moves->size);
    free_vector(moves);
}

/* Test white pawn on e2 (square 52) - standard starting position */
Test(pawn_move, white_pawn_e2_start) {
    Game game;
    FEN_to_game(&game, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Vector* moves = getMoveFromPiece(&game, 52);
    cr_assert_not_null(moves);
    /* e2 -> e3 (44), e4 (36) */
    cr_assert(has_move(moves, 44), "Should move to e3");
    cr_assert(has_move(moves, 36), "Should move to e4");
    cr_assert_eq(moves->size, 2, "Expected 2 moves, got %zu", moves->size);
    free_vector(moves);
}

/* Test black pawn on e7 (square 12) - standard starting position */
Test(pawn_move, black_pawn_e7_start) {
    Game game;
    FEN_to_game(&game, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Vector* moves = getMoveFromPiece(&game, 12);
    cr_assert_not_null(moves);
    /* e7 -> e6 (20), e5 (28) */
    cr_assert(has_move(moves, 20), "Should move to e6");
    cr_assert(has_move(moves, 28), "Should move to e5");
    cr_assert_eq(moves->size, 2, "Expected 2 moves, got %zu", moves->size);
    free_vector(moves);
}

/* ===== CAPTURES (with forward moves when square ahead empty) ===== */

/* Test white pawn capture (d4 = square 35, forward d5=27, captures c5=26, e5=28) */
/* FEN: rank 5 (24-31): 2p1p3 -> c5=26, e5=28 (2+1+1+1+3=8), d5=27 empty */
/*      rank 4 (32-39): 3P4 -> d4=35 (3+1+4=8) */
/*      rank 6 (16-23): 8 -> empty */
Test(pawn_move, white_pawn_capture) {
    Vector* moves = get_pawn_moves_from_fen("8/8/8/2p1p3/3P4/8/8/8 w - - 0 1", 35);
    cr_assert_not_null(moves);
    /* White pawn at d4 (35): forward d5 (27), captures c5 (26), e5 (28) */
    cr_assert(has_move(moves, 27), "White pawn should move forward to d5");
    cr_assert(has_move(moves, 26), "White pawn should capture on c5");
    cr_assert(has_move(moves, 28), "White pawn should capture on e5");
    cr_assert_eq(moves->size, 3, "Expected 3 moves (1 forward + 2 captures), got %zu", moves->size);
    free_vector(moves);
}

/* Test black pawn capture (d5 = square 27, forward d4=35, captures c4=34, e4=36) */
/* FEN: rank 5 (24-31): 3p4 -> d5=27 (3+1+4=8) */
/*      rank 4 (32-39): 2P1P3 -> c4=34, e4=36 (2+1+1+1+3=8), d4=35 empty */
/*      rank 3 (40-47): 8 -> empty */
Test(pawn_move, black_pawn_capture) {
    Vector* moves = get_pawn_moves_from_fen("8/8/8/3p4/2P1P3/8/8/8 b - - 0 1", 27);
    cr_assert_not_null(moves);
    /* Black pawn at d5 (27): forward d4 (35), captures c4 (34), e4 (36) */
    cr_assert(has_move(moves, 35), "Black pawn should move forward to d4");
    cr_assert(has_move(moves, 34), "Black pawn should capture on c4");
    cr_assert(has_move(moves, 36), "Black pawn should capture on e4");
    cr_assert_eq(moves->size, 3, "Expected 3 moves (1 forward + 2 captures), got %zu", moves->size);
    free_vector(moves);
}

/* ===== EN PASSANT ===== */

/* Test white pawn en passant capture (also has forward move) */
/* White pawn at e5 (28), black pawn at d5 (27), en passant target d6 (19) */
/* FEN: rank 5 (24-31): 3pP3 -> d5=27, e5=28 (3+1+1+3=8) */
/*      rank 4 (32-39): 8 -> empty, so e6=20 is empty */
Test(pawn_move, white_pawn_en_passant) {
    Vector* moves = get_pawn_moves_from_fen("8/8/8/3pP3/8/8/8/8 w - d6 0 1", 28);
    cr_assert_not_null(moves);
    /* White pawn at e5 (28): forward e6 (20), en passant d6 (19) */
    cr_assert(has_move(moves, 20), "White pawn should move forward to e6");
    cr_assert(has_move(moves, 19), "White pawn should capture en passant on d6");
    cr_assert_eq(moves->size, 2, "Expected 2 moves (1 forward + 1 en passant), got %zu", moves->size);
    free_vector(moves);
}

/* Test black pawn en passant capture (also has forward move) */
/* Black pawn at d4 (35), white pawn at e4 (36), en passant target e3 (44) */
/* FEN: rank 4 (32-39): 3pP3 -> d4=35, e4=36 (3+1+1+3=8) */
/*      rank 3 (40-47): 8 -> empty, so d3=43 is empty */
Test(pawn_move, black_pawn_en_passant) {
    /* Black pawn at d4 (35), white at e4 (36), ep target e3 (44) */
    Vector* moves = get_pawn_moves_from_fen("8/8/8/8/3pP3/8/8/8 b - e3 0 1", 35);
    cr_assert_not_null(moves);
    /* Black pawn at d4 (35): forward d3 (43), en passant e3 (44) */
    cr_assert(has_move(moves, 43), "Black pawn should move forward to d3");
    cr_assert(has_move(moves, 44), "Black pawn should capture en passant on e3");
    cr_assert_eq(moves->size, 2, "Expected 2 moves (1 forward + 1 en passant), got %zu", moves->size);
    free_vector(moves);
}

/* Test en passant not available when no target */
/* White pawn at e5 (28), no en passant target, forward e6 (20) is empty */
Test(pawn_move, white_pawn_no_en_passant_without_target) {
    Vector* moves = get_pawn_moves_from_fen("8/8/8/3pP3/8/8/8/8 w - - 0 1", 28);
    cr_assert_not_null(moves);
    /* No en passant capture without target, but forward move exists */
    cr_assert(!has_move(moves, 19), "Should not have en passant without target");
    cr_assert(has_move(moves, 20), "Should have forward move to e6");
    cr_assert_eq(moves->size, 1, "Expected 1 forward move, got %zu", moves->size);
    free_vector(moves);
}

/* ===== PROMOTION ===== */

/* Test white pawn promotion moves (a7 = square 8 -> promotes to a8 = 0) */
/* FEN: rank 7 (8-15): P7 -> a7=8 (1+7=8) */
/*      rank 8 (0-7): 8 -> empty, so a8=0 is empty */
Test(pawn_move, white_pawn_promotion) {
    /* White pawn at a7 (square 8), one step from promotion */
    Vector* moves = get_pawn_moves_from_fen("8/P7/8/8/8/8/8/8 w - - 0 1", 8);
    cr_assert_not_null(moves);
    /* White pawn at a7 moves to a8 (square 0) - promotion */
    cr_assert(has_move(moves, 0), "White pawn should promote on a8");
    cr_assert_eq(moves->size, 1, "Expected 1 promotion move, got %zu", moves->size);
    free_vector(moves);
}

/* Test black pawn promotion moves (a2 = square 48 -> promotes to a1 = 56) */
/* FEN: rank 2 (48-55): p7 -> a2=48 (1+7=8) */
/*      rank 1 (56-63): 8 -> empty, so a1=56 is empty */
Test(pawn_move, black_pawn_promotion) {
    /* Black pawn at a2 (square 48), one step from promotion */
    Vector* moves = get_pawn_moves_from_fen("8/8/8/8/8/8/p7/8 b - - 0 1", 48);
    cr_assert_not_null(moves);
    /* Black pawn at a2 moves to a1 (square 56) - promotion */
    cr_assert(has_move(moves, 56), "Black pawn should promote on a1");
    cr_assert_eq(moves->size, 1, "Expected 1 promotion move, got %zu", moves->size);
    free_vector(moves);
}

/* Test pawn capture promotion (white pawn at b7=9, captures a8=0, c8=2, forward b8=1) */
/* FEN: rank 8 (0-7): p1p5 -> a8=0, c8=2 (1+1+1+5=8) */
/*      rank 7 (8-15): 1P6 -> b7=9 (1+1+6=8) */
/*      b8 (square 1) is empty */
Test(pawn_move, white_pawn_capture_promotion) {
    Vector* moves = get_pawn_moves_from_fen("p1p5/1P6/8/8/8/8/8/8 w - - 0 1", 9);
    cr_assert_not_null(moves);
    /* White pawn at b7: capture-promote a8 (0), capture-promote c8 (2), promote b8 (1) */
    cr_assert(has_move(moves, 0), "White pawn should capture-promote on a8");
    cr_assert(has_move(moves, 2), "White pawn should capture-promote on c8");
    cr_assert(has_move(moves, 1), "White pawn should promote forward on b8");
    cr_assert_eq(moves->size, 3, "Expected 3 promotion moves (2 captures + 1 forward), got %zu", moves->size);
    free_vector(moves);
}

/* Test pawn cannot move from promotion rank (white pawn at a8=0) */
Test(pawn_move, white_pawn_on_promotion_rank_no_moves) {
    /* White pawn already at a8 (square 0) - should have no moves */
    Vector* moves = get_pawn_moves_from_fen("P7/8/8/8/8/8/8/8 w - - 0 1", 0);
    cr_assert_not_null(moves);
    cr_assert_eq(moves->size, 0, "Pawn on promotion rank should have 0 moves, got %zu", moves->size);
    free_vector(moves);
}

/* ===== BLOCKED PAWNS ===== */

/* Test pawn blocked by own piece (white pawn at a2=48, own piece at a3=40) */
/* FEN: rank 3 (40-47): P7 -> a3=40 */
/*      rank 2 (48-55): P7 -> a2=48 */
Test(pawn_move, white_pawn_blocked_by_own_piece) {
    Vector* moves = get_pawn_moves_from_fen("8/8/8/8/8/P7/P7/8 w - - 0 1", 48);
    cr_assert_not_null(moves);
    /* Pawn at a2 blocked by pawn at a3 */
    cr_assert_eq(moves->size, 0, "Expected 0 moves (blocked), got %zu", moves->size);
    free_vector(moves);
}

/* Test pawn blocked by enemy piece (can't move forward, can't capture forward) */
/* FEN: rank 3 (40-47): p7 -> a3=40 (black) */
/*      rank 2 (48-55): P7 -> a2=48 (white) */
Test(pawn_move, white_pawn_blocked_by_enemy) {
    Vector* moves = get_pawn_moves_from_fen("8/8/8/8/8/p7/P7/8 w - - 0 1", 48);
    cr_assert_not_null(moves);
    /* Pawn at a2 blocked by enemy at a3 - cannot move forward, cannot capture forward */
    cr_assert_eq(moves->size, 0, "Expected 0 moves (blocked by enemy), got %zu", moves->size);
    free_vector(moves);
}

/* ===== EDGE CASES ===== */

/* Test pawn at edge of board (h-file) - no captures off board */
/* White pawn at h2 (square 55) */
Test(pawn_move, white_pawn_h_file_no_wrap) {
    Vector* moves = get_pawn_moves_from_fen("8/8/8/8/8/8/7P/8 w - - 0 1", 55);
    cr_assert_not_null(moves);
    /* Pawn at h2 moves to h3 (47) and h4 (39) - no captures off board */
    cr_assert(has_move(moves, 47), "White pawn should move to h3");
    cr_assert(has_move(moves, 39), "White pawn should move to h4");
    cr_assert_eq(moves->size, 2, "Expected 2 moves, got %zu", moves->size);
    free_vector(moves);
}

/* Test pawn at edge of board (a-file) - no captures off board */
/* White pawn at a2 (square 48) */
Test(pawn_move, white_pawn_a_file_no_wrap) {
    Vector* moves = get_pawn_moves_from_fen("8/8/8/8/8/8/P7/8 w - - 0 1", 48);
    cr_assert_not_null(moves);
    /* Should only have forward moves, no captures to non-existent squares */
    cr_assert_eq(moves->size, 2, "Expected 2 moves (no wrap), got %zu", moves->size);
    free_vector(moves);
}