#ifndef KM_BOARD_H
#define KM_BOARD_H

#include <knightmind/type.h>

/* Text <-> enum helpers for squares and pieces. Bitboard operations live in bitboard.h. */
const char *square_to_string(Square s);          /* "e4"; "-" for SQ_NONE / invalid */
Square      square_from_string(const char *str); /* SQ_NONE on error */
char        piece_to_char(Piece p);              /* 'P','n',...; ' ' for PIECE_NONE */
Piece       piece_from_char(char c);             /* PIECE_NONE on error */

#endif