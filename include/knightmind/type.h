#ifndef KM_TYPES_H
#define KM_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

//  ----------------------          Engine  Configrations       -----------------------------------------
#define KM_ENGINE_NAME "Knight Mind"
#define KM_ENGINE_VERSION "0.1.0"

#define MAX_MOVES           256                 // Upper bound for any legal position
#define MAX_PLY             128                 // Maximum depth search from root
#define MAX_GAME_PLY        1024                // Maximum piles kept in UNDO history


/*  ----------------------          Primitive  Types       -----------------------------------------
    Bitboard:
        64-bit integer representation of board
        0 for A1 and 63 for H8
    
    Key:
        64-bit hash to uniquely identify position for transport and repetition detection
    
    Score:
        32-bit signed evaluation score
*/
typedef uint64_t Bitboard;
typedef uint64_t Key;
typedef int32_t Score;

/*  ----------------------          Colours and Piece      -----------------------------------------
    COLOUR_NB -> Total Number of colors
    PT_NONE -> Empty Piece Type
*/

typedef enum{
    WHITE=0,BLACK=1,
    COLOUR_NB=2
} Colour;

typedef enum {
    PT_NONE = 0,
    PT_PAWN,
    PT_KNIGHT,
    PT_BISHOP,
    PT_ROOK,
    PT_QUEEN,
    PT_KING,
    PIECE_TYPE_NB = 7
} PieceType;

/*  ----------------------          Piece   Representation      -----------------------------------------
    Piece = (colour << 3) | piece_type

    White piece -> 1 to 6
    Black piece -> 9 to 14
    PIECE_NONE -> 0 represents an empty square

    Upper bits -> Color
    Lower bits -> Piece type
*/
typedef enum {
    PIECE_NONE = 0,

    W_PAWN = 1,
    W_KNIGHT,
    W_BISHOP,
    W_ROOK,
    W_QUEEN,
    W_KING,

    B_PAWN = 9,
    B_KNIGHT,
    B_BISHOP,
    B_ROOK,
    B_QUEEN,
    B_KING,

    PIECE_NB = 16
} Piece;

static inline Piece     make_piece(Colour c, PieceType t) { return (Piece)((c << 3) | t); }
static inline Colour     piece_color(Piece p)             { return (Colour)(p >> 3); }
static inline PieceType piece_type(Piece p)              { return (PieceType)(p & 7); }
static inline Colour     color_flip(Colour c)              { return (Colour)(c ^ 1); }

//  =====================================================================================================
//  ----------------------          Engine  Configrations       -----------------------------------------
//  =====================================================================================================
typedef enum {
    SQ_A1, SQ_B1, SQ_C1, SQ_D1, SQ_E1, SQ_F1, SQ_G1, SQ_H1,
    SQ_A2, SQ_B2, SQ_C2, SQ_D2, SQ_E2, SQ_F2, SQ_G2, SQ_H2,
    SQ_A3, SQ_B3, SQ_C3, SQ_D3, SQ_E3, SQ_F3, SQ_G3, SQ_H3,
    SQ_A4, SQ_B4, SQ_C4, SQ_D4, SQ_E4, SQ_F4, SQ_G4, SQ_H4,
    SQ_A5, SQ_B5, SQ_C5, SQ_D5, SQ_E5, SQ_F5, SQ_G5, SQ_H5,
    SQ_A6, SQ_B6, SQ_C6, SQ_D6, SQ_E6, SQ_F6, SQ_G6, SQ_H6,
    SQ_A7, SQ_B7, SQ_C7, SQ_D7, SQ_E7, SQ_F7, SQ_G7, SQ_H7,
    SQ_A8, SQ_B8, SQ_C8, SQ_D8, SQ_E8, SQ_F8, SQ_G8, SQ_H8,

    SQ_NONE = 64,
    SQUARE_NB = 64
} Square;


/* File indices range from A (0) to H (7). */
typedef enum {
    FILE_A, FILE_B, FILE_C, FILE_D, FILE_E, FILE_F, FILE_G, FILE_H,
    FILE_NB
} File;

/* Rank indices range from 1 (0) to 8 (7). */
typedef enum {
    RANK_1, RANK_2, RANK_3, RANK_4, RANK_5, RANK_6, RANK_7, RANK_8,
    RANK_NB
} Rank;

// Extract file using last 3 bits 7(111)
static inline File file_of(Square s) {
    return (File)(s&7);
}

// Extract file bits by shifting away file bits
static inline Rank rank_of(Square s) {
    return (Rank)(s>>3);
}

// Construct square from file and rank
static inline Square make_file(File f,Rank r) {
    return (Square)((r<<3) | f);
}

// Check whether square is in valid range [0,63] 
static inline bool is_square(Square s) {
    return (unsigned)s < SQUARE_NB;
}

// Pawn - movement direction
static inline int pawn_push(Colour c) {
    // White moves towards increasing square index and black decreasing
    return c ==  WHITE ? 8 : -8;
}



/*  ----------------------          Castling  Rights        -----------------------------------------
    Represented by a bitmask
    Each right is occupy one bit
*/
typedef enum {
    CASTLE_NONE = 0,

    // White kingisde castle e1->g1 and e1 -> c1
    CASTLE_WK=1, CASTLE_WQ=2,

    // Same for black king e8->g8 and e8 ->c8
    CASTLE_BK=4,CASTLE_BQ=8,

    // All rights available (Initial condition)
    CASTLE_ALL = 15
} CastlingRights;

/*  ----------------------          Move    Representation        ----------------------------------------
    Move is stored in 16 bits
    Bits 0-5 : Destination square 
    Bit 6-11 : Source squre
    Bit 12-15 : Move flag

    Move flag describe special moves (Capture, Promotion, Castling, Double pawn push)
*/
typedef uint16_t Move;

/*  ----------------------          Flag    Encoding              ----------------------------------------
    0-3  : Quiet moves and special non-capture moves.
    4-5  : Captures and en passant captures.
    6-7  : Reserved.
    8-11 : Non-capture promotions.
    12-15: Capture promotions.
*/
typedef enum {
    MF_QUIET        = 0,
    MF_DOUBLE_PUSH  = 1,
    MF_KING_CASTLE  = 2,
    MF_QUEEN_CASTLE = 3,

    MF_CAPTURE      = 4,
    MF_EP_CAPTURE   = 5,

    /* Flags 6 and 7 are currently reserved. */

    MF_PROMO_N      = 8,
    MF_PROMO_B      = 9,
    MF_PROMO_R      = 10,
    MF_PROMO_Q      = 11,

    MF_PROMO_CAP_N  = 12,
    MF_PROMO_CAP_B  = 13,
    MF_PROMO_CAP_R  = 14,
    MF_PROMO_CAP_Q  = 15
} MoveFlag;

//  =======================================================================================================
/*  ----------------------          Special Move Constraints       ----------------------------------------
    MOVE_NONE : Represent absence of moves
    MOVE_NULL : Used internalluy by search algorithms 
*/
//  =======================================================================================================
#define MOVE_NONE ((Move)0)
#define MOVE_NULL ((Move)0xFFFF)

static inline Move move_make(Square source,Square dest, MoveFlag f) {
    return (Move)(dest | (source << 6) | (f << 12));
}

// Extract destination square
static inline Square move_dest(Move m) {
    return (Square)(m & 0x3F);
}

// Extract source from bits 6-11
static inline Square move_source(Move m) {
    return (Square)((m>>6) & 0x3F);
}

// Extract move flag from bits 12-15
static inline MoveFlag move_flag(Move m) {
    return (MoveFlag)(m>>12);
}

// Check whether a move is a capture, promotion or castling
static inline bool move_is_capture(Move m) {
    return (m>>12) & 4;
}

static inline bool move_is_promotion(Move m) {
    unsigned f = m>>12;
    return f & 8;
}

static inline bool move_is_castle(Move m) {
    unsigned f = m>>12;
    return f==2 || f==3;
}

// CHeck whether move is empassant capture
static inline bool move_is_ep(Move m) {
    return m>>12 == MF_EP_CAPTURE;
}

// Quiet move is one without a capture or a promotion
static inline bool move_is_quiet(Move m) {
    return !move_is_capture(m) && !move_is_promotion(m);
}


//  =======================================================================================================
/*  ----------------------              Move    List                ----------------------------------------
    Generated moves for a position
    moves[] : Array containing encoded position
    scores[] : Moves ordering scores used by search to determine which moves should be search first
    count : Number of valid moves stored in list
*/
//  =======================================================================================================
typedef struct {
    Move moves[MAX_MOVES];
    int scores[MAX_MOVES];
    int count;
}MoveList;


//  =======================================================================================================
//  ----------------------          Position and Undo History       ----------------------------------------
//  =======================================================================================================
typedef struct {
    Move move;          // Previous move
    Piece captured;
    uint8_t castling;   // Castling rights before the move
    Square ep_Squre;    // En-passent target before move or SQ_NONE
    uint8_t halfmove_clock;
    Key key;            // Zobdrist Hash key
} Undo;


typedef struct {
    /* Position representation
        1. Bitboards for efficient move generation and attack calculation
        2. board[] for direct square-to-piece lookup
    */

    /* Piece placement
        by_type :
            Bitboard for each piece type, regardless of colour
            PT_None(idx = 0 ) is unused

        by_colour : Bitboard contain all pieces belonging to each colour
        occupied : Combined bitboard containing all occupied squares

        board : 
            board[square] -> Piece occupying the square
            Piece_None if square is empty
        
        king_sq :
            Store current square of each player king
            Used to check attacks
    */
    Bitboard by_type[PIECE_TYPE_NB];
    Bitboard by_colour[COLOUR_NB];
    Bitboard occupied;

    Piece board[SQUARE_NB];
    Square king_sq[COLOUR_NB];

    //  Game State
    Colour side_to_move;            // Player whose turn
    uint8_t castling;               // Current available castling right
    Square ep_square;               // Enpassant target square, SQ_NONE if unavailable
    uint8_t halfmove_clock;         // Number of halfmoves since last pawn move/capture (50-move rule)
    uint16_t fullmove_number;       // Start at 1 and increment after every Black move

    // Hashing
    /*  Zobrish Hash
        Contain piece placement and colors, Side to move
        Castling right, En-passent move
    */
    Key key;

    // History
    int history_ply;
    Undo history[MAX_GAME_PLY];
} Position;

//  =======================================================================================================
//  ----------------------          Position accessors             ----------------------------------------
//  =======================================================================================================

// Return all piece of type and colour
static inline Bitboard pos_pieces(const Position *p, Colour c, PieceType t) {
    return p->by_type[t] & p->by_colour[c];
}

// Return piece occupying a given square (PIECE_NONE is empty)
static inline Piece pos_piece_on(const Position *p,Square s) {
    return p->board[s];
}

//  =======================================================================================================
//  ----------------------              Score   Search             ----------------------------------------
//  =======================================================================================================
#define SCORE_ZERO      0                   // Neutral score
#define SCORE_DRAW      0                   // Score to assigned position
#define SCORE_MATE      32000               // Base checkmate score
#define SCORE_INFINITE  32001               // Upper bound search representing positive infinity
#define SCORE_NONE      32002               // Uninitialized
#define SCORE_MATE_IN_MAX   (SCORE_MATE - MAX_PLY)


static inline Score mate_in(int p) {
    return SCORE_MATE - p;
}

static inline Score mated_in(int p) {
    return -SCORE_MATE +p;
}

// Check whether score represent forced mate
static inline bool score_is_mate(Score s) {
    return s>=SCORE_MATE_IN_MAX || s<=-SCORE_MATE_IN_MAX;
}

//  =======================================================================================================
//  ----------------------              Sanity Checks              ----------------------------------------
//  =======================================================================================================
#ifdef __cplusplus
    static_assert(sizeof(Move) == 2, "Move must be 16 bits");
    static_assert(sizeof(Bitboard) == 8, "BitBoard must be 64 bits");
    static_assert(SQUARE_NB == 64, "Board must have 64 squares");
#else
    _Static_assert(sizeof(Move) == 2, "Move must be 16 bits");
    _Static_assert(sizeof(Bitboard) == 8, "BitBoard must be 64 bits");
    _Static_assert(SQUARE_NB == 64, "Board must have 64 squares");
#endif

#endif