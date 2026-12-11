#include "game.h"
#include <stdint.h>
#include <string.h>

#define TETROMINO_SIZE 0x4u 

#define TETROMINO_TYPE_MAX_VALUE 0x7u // 0..7
#define X_POSITION_MAX_VALUE 0xFu // 0..15
#define Y_POSITION_MAX_VALUE  0x1Fu // 0..31
#define ROTATION_MAX_VALUE 0x3u // 0..3

/** bit packing order */
#define TETROMINO_TYPE_SHIFT 0x0u // bit 0..2
#define X_POSITION_SHIFT 0x3u // bit 3..6
#define Y_POSITION_SHIFT 0x7u // bit 7..11 
#define ROTATION_SHIFT 0xcu // bit 12..13

static uint16_t active_piece = 0;

typedef enum {
    TETROMINO_EMPTY = 0, 
    TETROMINO_I = 1, 
    TETROMINO_O = 2, 
    TETROMINO_T = 3, 
    TETROMINO_S = 4, 
    TETROMINO_Z = 5, 
    TETROMINO_J = 6, 
    TETROMINO_L = 7 
} TetrominoType;

typedef enum {
    ROTATION_NONE  = 0,
    ROTATION_RIGHT = 1,
    ROTATION_FULL  = 2,
    ROTATION_LEFT  = 3,
} Rotation;

static uint16_t encode(TetrominoType piece,
                int8_t x, 
                int8_t y, 
                Rotation rotation)
{
    uint16_t result = 0;
    result |= ((uint16_t)piece & TETROMINO_TYPE_MAX_VALUE) << TETROMINO_TYPE_SHIFT;
    result |= ((uint16_t)x & X_POSITION_MAX_VALUE) << X_POSITION_SHIFT;
    result |= ((uint16_t)y & Y_POSITION_MAX_VALUE) << Y_POSITION_SHIFT;
    result |= ((uint16_t)rotation & ROTATION_MAX_VALUE) << ROTATION_SHIFT;
 
    return result;
}

static TetrominoType decode_piece_type(uint16_t info)
{
    return (TetrominoType)((info) & TETROMINO_TYPE_MAX_VALUE);
}

static uint8_t decode_piece_x(uint16_t info)
{
    return (uint8_t)((info >> X_POSITION_SHIFT) & X_POSITION_MAX_VALUE);
}

static uint8_t decode_piece_y(uint16_t info)
{
    return (uint8_t)((info >> Y_POSITION_SHIFT) & Y_POSITION_MAX_VALUE);
}

static Rotation decode_piece_rotation(uint16_t info)
{
    return (Rotation)((info >> ROTATION_SHIFT) & ROTATION_MAX_VALUE);
}

static uint16_t to_bit_mask(TetrominoType type)
{
    switch (type) 
    {
        case TETROMINO_EMPTY: return 0x0000u;
        case TETROMINO_I:     return 0x0F00u;
        case TETROMINO_O:     return 0x6600u;
        case TETROMINO_T:     return 0x4E00u;
        case TETROMINO_S:     return 0x6C00u;
        case TETROMINO_Z:     return 0xC600u;
        case TETROMINO_J:     return 0x8E00u;
        case TETROMINO_L:     return 0x2E00u;
        default:
            return 0;
    }
}

static void set_piece_x(uint16_t *piece, uint8_t x)
{
    *piece = (*piece & ~((uint16_t)X_POSITION_MAX_VALUE << X_POSITION_SHIFT))
           | (((uint16_t)x & X_POSITION_MAX_VALUE) << X_POSITION_SHIFT);
}

static void set_piece_y(uint16_t *piece, uint8_t y)
{
    *piece = (*piece & ~((uint16_t)Y_POSITION_MAX_VALUE << Y_POSITION_SHIFT))
           | (((uint16_t)y & Y_POSITION_MAX_VALUE) << Y_POSITION_SHIFT);
}

/* Ensure that, x, y will not over-/underflow before calling these functions!! **/
static inline void increment_piece_y(uint16_t *piece)
{
    *piece += (1u << Y_POSITION_SHIFT);
}

static inline void decrement_piece_y(uint16_t *piece)
{
    *piece -= (1u << Y_POSITION_SHIFT);
}

static inline void increment_piece_x(uint16_t *piece)
{
    *piece += (1u << X_POSITION_SHIFT);
}

static inline void decrement_piece_x(uint16_t *piece)
{
    *piece -= (1u << X_POSITION_SHIFT);
}

static void set_piece_rotation(uint16_t *piece, Rotation rotation)
{
    *piece = (*piece & ~((uint16_t)ROTATION_MAX_VALUE << ROTATION_SHIFT))
           | (((uint16_t)rotation & ROTATION_MAX_VALUE) << ROTATION_SHIFT);
}

static uint16_t rotate_mask(uint16_t mask, Rotation rotation, TetrominoType type)
{
    if (type == TETROMINO_O) return mask;
    uint8_t rotation_center = 2; 
    if (type == TETROMINO_I) rotation_center = 3;
    uint16_t result = 0;
    for (uint8_t x = 0; x < TETROMINO_SIZE; x++) {
        for (uint8_t y = 0; y < TETROMINO_SIZE; y++) {
            if (!(mask & (1u << (15 - (x * 4 + y))))) continue;
            uint8_t new_x, new_y;
            switch (rotation) {
                case ROTATION_RIGHT:
                    new_x = y;
                    new_y = rotation_center - x;
                    break;

                case ROTATION_LEFT:
                    new_x = rotation_center - y;
                    new_y = x;
                    break;

                case ROTATION_FULL:
                    new_x = rotation_center - x;
                    new_y = rotation_center - y;
                    break;

                default:
                    new_x = x;
                    new_y = y;
                    break;
            }
            result |= (1u << (15 - (new_x * 4 + new_y)));
        }
    }
    return result;
}

static uint16_t get_piece_mask(uint16_t piece)
{
    return rotate_mask(
        to_bit_mask(decode_piece_type(piece)),
        decode_piece_rotation(piece),
        decode_piece_type(piece)
    );
}

static void set_piece(uint16_t piece, Board* board)
{
    uint8_t abs_x = decode_piece_x(piece);
    uint8_t abs_y = decode_piece_y(piece);
    uint16_t mask = get_piece_mask(piece);
    for(uint8_t x = 0; x < TETROMINO_SIZE; x++){
        for(uint8_t y = 0; y < TETROMINO_SIZE; y++){
            // x vertical; y horizontal
            if(mask & (1u << (15 - (x * 4 + y)))){
                board->cells[abs_x + x][abs_y + y] = decode_piece_type(piece);
            }
        }
    }
}

static void remove_from_board(uint16_t piece, Board *board)
{
    uint8_t abs_x = decode_piece_x(piece);
    uint8_t abs_y = decode_piece_y(piece);
    uint16_t mask = get_piece_mask(piece);

    for (uint8_t x = 0; x < TETROMINO_SIZE; x++) {
        for (uint8_t y = 0; y < TETROMINO_SIZE; y++) {
            if (mask & (1u << (15 - (x * 4 + y)))) {
                board->cells[abs_x + x][abs_y + y] = TETROMINO_EMPTY;
            }
        }
    }
}

static void spawn_new_piece()
{
    active_piece = encode(TETROMINO_I, (uint8_t)6, (uint8_t)0, ROTATION_NONE);
}


/** Checks if a piece can be placed in the board */
static uint8_t can_place(uint16_t piece, const Board *board)
{
    uint8_t abs_x = decode_piece_x(piece);
    uint8_t abs_y = decode_piece_y(piece);
    uint16_t mask = get_piece_mask(piece);

    for (uint8_t x = 0; x < TETROMINO_SIZE; x++) {
        for (uint8_t y = 0; y < TETROMINO_SIZE; y++) {
            if (!(mask & (1u << (15 - (x * 4 + y))))) continue;

            uint8_t bx = abs_x + x;
            uint8_t by = abs_y + y;

            if (bx > X_POSITION_MAX_VALUE || by > Y_POSITION_MAX_VALUE) return 0;
            if (board->cells[bx][by] != TETROMINO_EMPTY) return 0;
        }
    }
    return 1;
}

static void drop_piece(uint16_t *piece, Board *board)
{
    // avoid self-collision
    remove_from_board(*piece, board);
    // create a copy, and test dropping. If success put it
    uint16_t moved = *piece;
    increment_piece_y(&moved);                 

    if (can_place(moved, board)) {
        *piece = moved;
        set_piece(*piece, board);
    } else {
        set_piece(*piece, board);              
        spawn_new_piece();                     
    }
}

static void rotate_piece(uint16_t* piece, Board *board)
{
    remove_from_board(*piece, board);

    uint16_t moved = *piece;
    Rotation rotation = decode_piece_rotation(moved);
    rotation = (Rotation)((rotation + 1) & ROTATION_MAX_VALUE);
    set_piece_rotation(&moved, rotation);

    if (can_place(moved, board)) {
        *piece = moved;
        set_piece(*piece, board);
    } else {
        set_piece(*piece, board);              
    }
}

void game_init(GameState *game)
{
    memset(game, 0, sizeof(GameState));
    spawn_new_piece();
}

void game_reset(GameState *game)
{
}

void game_update(GameState *game)
{
    drop_piece(&active_piece, &game->board);
}

void game_move_left(GameState *game)
{
    remove_from_board(active_piece, &game->board);
    uint16_t moved = active_piece;
    increment_piece_x(&moved);                 

    if (can_place(moved, &game->board)) {
        active_piece = moved;
        set_piece(active_piece, &game->board);
    } else {
        set_piece(active_piece, &game->board);              
    }
}

void game_move_right(GameState *game)
{
    remove_from_board(active_piece, &game->board);
    uint16_t moved = active_piece;
    decrement_piece_x(&moved);                 

    if (can_place(moved, &game->board)) {
        active_piece = moved;
        set_piece(active_piece, &game->board);
    } else {
        set_piece(active_piece, &game->board);              
    }
}

void game_rotate(GameState *game)
{
    rotate_piece(&active_piece, &game->board);
}

void game_soft_drop(GameState *game)
{
    drop_piece(&active_piece, &game->board);
}

void game_hard_drop(GameState *game)
{
}

