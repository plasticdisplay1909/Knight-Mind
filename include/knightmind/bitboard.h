#ifndef KM_BITBOARD_H
#define KM_BITBOARD_H

#include <knightmind/type.h>

//  =======================================================================================================
//  ----------------------                  Constants              ----------------------------------------
//  =======================================================================================================
#define BB_EMPTY     ((Bitboard)0)
#define BB_ALL       (~(Bitboard)0)

#define BB_FILE_A    ((Bitboard)0x0101010101010101ULL)
#define BB_FILE_B    (BB_FILE_A << 1)
#define BB_FILE_C    (BB_FILE_A << 2)
#define BB_FILE_D    (BB_FILE_A << 3)
#define BB_FILE_E    (BB_FILE_A << 4)
#define BB_FILE_F    (BB_FILE_A << 5)
#define BB_FILE_G    (BB_FILE_A << 6)
#define BB_FILE_H    (BB_FILE_A << 7)

#define BB_RANK_1    ((Bitboard)0x00000000000000FFULL)
#define BB_RANK_2    (BB_RANK_1 << 8)
#define BB_RANK_3    (BB_RANK_1 << 16)
#define BB_RANK_4    (BB_RANK_1 << 24)
#define BB_RANK_5    (BB_RANK_1 << 32)
#define BB_RANK_6    (BB_RANK_1 << 40)
#define BB_RANK_7    (BB_RANK_1 << 48)
#define BB_RANK_8    (BB_RANK_1 << 56)

#define BB_LIGHT_SQUARES ((Bitboard)0x55AA55AA55AA55AAULL)
#define BB_DARK_SQUARES  ((Bitboard)0xAA55AA55AA55AA55ULL)

//  ----------------------                  Masks              ----------------------------------------
static inline Bitboard bb_square(Square s) {
    // Return a bitboard containing only square s
    // s must be valid [0,63]
    return (Bitboard)1 << s;
}

static inline Bitboard bb_file(File f) {
    // Return mask containing all square of file f
    return BB_FILE_A << f;
}

static inline Bitboard bb_rank(Rank r) {
    // Return rank containing all square of rank r
    return BB_RANK_1 << (8*r);
}


//  ----------------------                  Bit Counting              ----------------------------------------
#if defined(__GNUC__) || defined(__clang__)
static inline int bb_popcount(Bitboard b) { return __builtin_popcountll(b); }
static inline Square bb_lsb(Bitboard b) { return (Square)__builtin_ctzll(b); }
static inline Square bb_msb(Bitboard b) { return (Square)(63 ^ __builtin_clzll(b)); }
#else
int    bb_popcount(Bitboard b);   /* portable fallbacks implemented in board/bitboard.c */
Square bb_lsb(Bitboard b);
Square bb_msb(Bitboard b);
#endif

// Removes least-significant set square from b.
static inline Square bb_pop_lsb(Bitboard *b){
    Square s = bb_lsb(*b);
    *b &= *b - 1;
    return s;
}


//  ----------------------                  Basic Operations              ----------------------------------------
static inline bool bb_is_empty(Bitboard b){
    return b==0;
}

static inline bool bb_more_than_one(Bitboard b) {
    return (b&(b-1))!=0; 
}

static inline bool bb_test(Bitboard b,Square s) { 
    return (b>>s) & 1; 
}

static inline Bitboard bb_set(Bitboard b, Square s) { 
    return b | bb_square(s);
}

static inline Bitboard bb_clear(Bitboard b, Square s) { 
    return b & ~bb_square(s); 
}



//  ---------------------             Directional Shift              ----------------------------------------
static inline Bitboard bb_north(Bitboard b) {
    return b << 8;
}

static inline Bitboard bb_south(Bitboard b) {
    return b >> 8;
}

static inline Bitboard bb_east(Bitboard b) {
    return (b & ~BB_FILE_H) << 1;
}

static inline Bitboard bb_west(Bitboard b) {
    return (b & ~BB_FILE_A) >> 1;
}

static inline Bitboard bb_north_east(Bitboard b) { 
    return (b & ~BB_FILE_H) << 9; 
}

static inline Bitboard bb_north_west(Bitboard b) {
    return (b & ~BB_FILE_A)<<7;
}

static inline Bitboard bb_south_east(Bitboard b) {
    return (b & ~BB_FILE_H) >> 7; 
}

static inline Bitboard bb_south_west(Bitboard b) { 
    return (b & ~BB_FILE_A) >> 9; 
}


//  =======================================================================================================
//  ----------------------              Pawn Movements             ----------------------------------------
//  =======================================================================================================
static inline Bitboard bb_pawn_push(Bitboard pawn, Colour c) {
    // Generate single square movement of pawn
    // It do not check for occupancy, blocking, double push or promotion
    return c== WHITE ? bb_north(pawn) : bb_south(pawn);
}

static inline Bitboard bb_pawn_attack_east(Bitboard pawn, Colour c) {
    // Generate eastward pawn attack
    // This do not checks for oppenent occupancy on square
    return c==WHITE ? bb_north_east(pawn) : bb_south_east(pawn);
}

static inline Bitboard bb_pawn_attack_west(Bitboard pawn, Colour c) {
    return c==WHITE ? bb_north_west(pawn) : bb_south_west(pawn);
}



//  ----------------------              Distance helpers            ----------------------------------------
static inline int bb_abs(int x) { return x < 0 ? -x : x; }
static inline int sq_file_distance(Square a, Square b) { return bb_abs((int)file_of(a) - (int)file_of(b)); }
static inline int sq_rank_distance(Square a, Square b) { return bb_abs((int)rank_of(a) - (int)rank_of(b)); }
static inline int sq_distance(Square a, Square b) {
    int df=sq_file_distance(a,b);
    int dr=sq_file_distance(a,b);

    return df>dr ? df : dr;
}

//  ----------------------              Debug Helper            ----------------------------------------
#define BB_STRING_SIZE 128
char *bb_to_string(Bitboard b, char buf[BB_STRING_SIZE]);
#endif 
