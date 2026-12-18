#include <knightmind/board.h>

static const char *const SQUARE_NAMES[SQUARE_NB] = {
    "a1","b1","c1","d1","e1","f1","g1","h1",
    "a2","b2","c2","d2","e2","f2","g2","h2",
    "a3","b3","c3","d3","e3","f3","g3","h3",
    "a4","b4","c4","d4","e4","f4","g4","h4",
    "a5","b5","c5","d5","e5","f5","g5","h5",
    "a6","b6","c6","d6","e6","f6","g6","h6",
    "a7","b7","c7","d7","e7","f7","g7","h7",
    "a8","b8","c8","d8","e8","f8","g8","h8"
};

// Piece to FEN-style char
// 0 - none, 1-6 - White pieces, 7-8 - Unused, 9-14 - Black
static const char PIECE_CHARS[PIECE_NB + 1] = " PNBRQK  pnbrqk ";


// Convert valid square into algebric notation
const char *square_to_string(Square s) {
    // SQ_None -> '-' for invalid
    return is_square(s) ? SQUARE_NAMES[s] : "-";
}

// Convert algebric notation to square index 
Square square_from_string(const char *s) {
    if (!s || s[0]=='\0' || s[1]=='\0' || s[2]!='\0')
        return SQ_NONE;
    
    char f=s[0],r=s[1];
    if (f<'a' || f>'h' || r<'1' || r>'8') 
        return SQ_NONE;
    
    return make_file((File)(f-'a'), (Rank)(r-'1'));
}


// Convert piece enum to corresponding charecter
char piece_to_char(Piece P) {
    return ((unsigned)P < PIECE_NB) ? PIECE_CHARS[P] : ' ';
}

// Convert piece char to corresponding enum
Piece piece_from_char(char c) {
    if (c==' ') return PIECE_NONE;

    for (int i=W_PAWN ; i<=B_KING;i++) {
        if (PIECE_CHARS[i] == c)
            return (Piece)i;
    }

    return PIECE_NONE;
}