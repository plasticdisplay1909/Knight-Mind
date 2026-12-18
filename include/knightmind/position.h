#ifndef KM_POSITION_H
#define KM_POSITION_H

#include <stdio.h>
#include <knightmind/type.h>
#include <knightmind/bitboard.h>


// Standard chess position in FEN notation
#define START_FEN "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

//  ----------------------          Position Helpers       ----------------------------------------
static inline bool pos_has_non_pawn(const Position *p, Colour c) {
    return ( p-> by_colour[c] & ~(p->by_type[PT_PAWN] | p->by_type[PT_KING])) != 0;
}

//  =======================================================================================================
//  ----------------------                Setup and FEN             ---------------------------------------
//  =======================================================================================================

// Initialize position to standard start
void pos_init_start(Position *p);

// Load position from FEN notation
// Return false on parsing or validation failure with original position unchanged
bool pos_set_fen(Position *p, const char *fen);

// Convert current position to FEN notation
// Atleast 100 bytes buffer size
void pos_to_fen(const Position *p, char *buf, size_t size);

// Validate position with error message
bool pos_validate(const Position *p, char *err, size_t err_size);

// Print current position for debugging
void pos_print(const Position *p,FILE *out);

//  =======================================================================================================
//  ----------------------                UNDO Moves                 ---------------------------------------
//  =======================================================================================================


// Apply pseudo legal move at position, Must ensure sufficient undo information is available
// CHeck king safety afterwards
void pos_make_move(Position *p, Move m);

// Restore previous state
void pos_undo_move(Position *p, Move m);

// Apply and restore null move for search purpose
void pos_make_null(Position *p);
void pos_undo_null(Position *p);

//  =======================================================================================================
//  ----------------------                Check Moves                 ---------------------------------------
//  =======================================================================================================


// Check if side currently to move in check
bool pos_in_check(const Position *p);

// After making a move, check whether moving side king is safe
bool pos_king_safe(const Position *p);


//  =======================================================================================================
//  ----------------------                Draw Detection            ---------------------------------------
//  =======================================================================================================


// Check whether current position has occured previously within history
bool pos_is_repetition(const Position *p);

// Check 50-move rule, Caller must check for checkmate precedence
bool pos_is_fifty_move_draw(const Position *p);

// Check whether niether side has sufficient material to checkmate
bool pos_insufficient_material(const Position *p);


//  ----------------------                Zobrist Hashing           ---------------------------------------
// Recomputes complete position key,
Key pos_compute_key(const Position *p);


//  ----------------------             Piece Manipulation           ---------------------------------------

// Low level board operations
// Caller are responsible for updating Zobrist key

void pos_put_piece(Position *pos, Piece p, Square s);
void pos_remove_piece(Position *pos,Square s);
void pos_move_piece(Position *p, Square source, Square dest);

#endif
