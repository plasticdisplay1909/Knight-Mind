#ifndef KM_ERROR_H
#define KM_ERROR_H

#include <stddef.h>
#include <knightmind/type.h>

//  =======================================================================================================
//  ----------------------              Status Codes               ----------------------------------------
//  =======================================================================================================

typedef enum {
    // General purpose
    KM_OK =  0,
    KM_ERR_Invalid_Arg = -1,            // Null pointer or Invalid argument
    KM_ERR_NoMem = -2,                  // Memory allocation Failed
    KM_ERR_IO = -3,                     // Stream operation Failed
    KM_ERR_Not_Init = -4,               // Module used before initialization
    KM_ERR_Overflow = -5,               // Capacity exceeded
    KM_ERR_Mismatch = -6,               // Result differ from expected result

    // Position and parsing Error
    KM_ERR_FEN_Syntax = -20,            // Malformed FEN String
    KM_ERR_FEN_Piece = -21,             // Invalid piece placement field
    KM_ERR_FEN_Side = -22,              // Invalid side-to-move field
    KM_ERR_FEN_Castling = -23,          // Invalid castling rights field
    KM_ERR_FEN_EP = -24,                // Invalid Em-passant target
    KM_ERR_FEN_Clock = -25,             // Invalid halfmove or full move counter
    KM_ERR_Illegal_Pos = -26,           // Position is structurally impossible

    // Move generation and notation errors. 
    KM_ERR_Illegal_Move = -40,          // Move is illegal in the current position.
    KM_ERR_Move_Syntax = -41,           // Malformed UCI or SAN move notation.
    KM_ERR_Ambigous = -42,              // SAN notation matches multiple legal moves.
    KM_ERR_PGN_Syntax = -43,            // Malformed PGN game notation.

    /* UCI protocol errors. */
    KM_ERR_UCI_SYNTAX = -60,            // Malformed UCI command.
    KM_ERR_UCI_UNKNOWN = -61,           // Unknown UCI command or option.
    KM_ERR_UCI_VALUE = -62              // UCI option value is out of range.
} KmStatus;

static inline bool km_ok(KmStatus s) {
    return s == KM_OK; 
}

static inline bool km_failed(KmStatus s) { 
    return s != KM_OK; 
}


const char *km_status_str(KmStatus status);


//  =======================================================================================================
//  ----------------------         Assertions and Failures         ----------------------------------------
//  =======================================================================================================

// Reports a implementation error and ends the execution
void km_fatal_impl(const char *file,int line,const char *msg);

// Trigger unconditional fatal error
#define KM_FATAL(msg) km_fatal_impl(__FILE__,__LINE__,(msg))

// Verify internal condition during development
#ifdef KM_DEBUG
#define KM_ASSERT(cond) do { if (!(cond)) km_fatal_impl(__FILE__, __LINE__, "assertion failed: " #cond); } while (0)
#else
#define KM_ASSERT(cond) ((void)0)
#endif

#define KM_TRY(expr)                                                   \
    do { KmStatus km_try_st_ = (expr);                                 \
         if (km_try_st_ != KM_OK) return km_try_st_; } while (0)

void *km_aligned_alloc(size_t alignment, size_t size);

/* Releases memory from km_aligned_alloc(). Accepts NULL. */
void km_aligned_free(void *ptr);
#endif
