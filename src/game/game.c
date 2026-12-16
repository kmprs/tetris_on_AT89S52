#ifdef PLATFORM_MCS51
    #include <8051.h>
    #define CODE   __code
    #define XDATA  __xdata
#else
    #define CODE
    #define XDATA
#endif

#include "game.h"
#include <stdint.h>
#include <string.h>

#define TETROMINO_SIZE 0x4u 
#define TETROMINO_TYPE_MAX_VALUE 0x7u // 0..7
#define X_POSITION_MAX_VALUE 0xFu // 0..15
#define Y_POSITION_MAX_VALUE  0x1Fu // 0..31
#define ROTATION_MAX_VALUE 0x3u // 0..x3u

static uint8_t range_state = 0xA7;

                        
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

// bit packing would reduce the size of the active piece to 2 bytes, but potentially needs more
// instructions for unpacking
typedef struct {
    uint8_t type;
    int8_t x;
    int8_t y;
    uint8_t rotation;
} Tetromino;


static Tetromino active_piece;


static const CODE uint16_t piece_masks[8][4] = {
    {0x0000u, 0x0000u, 0x0000u, 0x0000u}, // EMPTY
    {0x0F00u, 0x2222u, 0x00F0u, 0x4444u}, // I    
    {0x6600u, 0x6600u, 0x6600u, 0x6600u}, // O    
    {0x4E00u, 0x4640u, 0x0E40u, 0x4C40u}, // T    
    {0x6C00u, 0x4620u, 0x06C0u, 0x8C40u}, // S    
    {0xC600u, 0x2640u, 0x0C60u, 0x4C80u}, // Z    
    {0x8E00u, 0x6440u, 0x0E20u, 0x44C0u}, // J    
    {0x2E00u, 0x4460u, 0x0E80u, 0xC440u}  // L
};


/*
 * No function here copies a Tetromino or passes one by value: everything works
 * directly on active_piece.
 */

/* Writes value into the board cells covered by the active piece */
static void paint_piece(Board *board, uint8_t value)
{
    uint16_t mask = piece_masks[active_piece.type][active_piece.rotation];

    for (uint8_t x = 0; x < TETROMINO_SIZE; x++) {
        for (uint8_t y = 0; y < TETROMINO_SIZE; y++) {
            if (mask & (0x8000u >> (x * 4 + y))) {
                board->cells[active_piece.x + x][active_piece.y + y] = value;
            }
        }
    }
}

static TetrominoType draw_random_tetromino_type(void){
    uint8_t lsb = range_state & 1;
    range_state >>= 1;
    if (lsb)
        range_state ^= 0xB8;
    return (TetrominoType)(range_state % 7) + 1;
}

/** Checks if the active piece fits where it currently is */
static uint8_t can_place(const Board *board)
{
    uint16_t mask = piece_masks[active_piece.type][active_piece.rotation];

    for (uint8_t x = 0; x < TETROMINO_SIZE; x++) {
        for (uint8_t y = 0; y < TETROMINO_SIZE; y++) {
            if (!(mask & (0x8000u >> (x * 4 + y)))) continue;

            int8_t bx = active_piece.x + x;
            int8_t by = active_piece.y + y;

            if (bx < 0 || bx >= BOARD_HEIGHT) return 0;
            if (by < 0 || by >= BOARD_WIDTH) return 0;
            if (board->cells[bx][by] != TETROMINO_EMPTY) return 0;
        }
    }
    return 1;
}

/** Spawns and draws a new piece; returns 0 if there is no room for it */
static uint8_t spawn_new_piece(Board *board)
{
    active_piece.type = draw_random_tetromino_type();
    active_piece.x = 6;
    active_piece.y = 0;
    active_piece.rotation = ROTATION_NONE;

    if (!can_place(board)) return 0;
    paint_piece(board, active_piece.type);
    return 1;
}

/** Moves and/or rotates the active piece if the target is free */
static uint8_t try_move(Board *board, int8_t dx, int8_t dy, uint8_t turns)
{
    uint8_t old_rotation = active_piece.rotation;
    uint8_t ok;

    paint_piece(board, TETROMINO_EMPTY);    // avoid self-collision

    active_piece.x += dx;
    active_piece.y += dy;
    active_piece.rotation = (old_rotation + turns) & ROTATION_MAX_VALUE;

    ok = can_place(board);
    if (!ok) {
        active_piece.x -= dx;
        active_piece.y -= dy;
        active_piece.rotation = old_rotation;
    }

    paint_piece(board, active_piece.type);
    return ok;
}


static void clear_full_rows(Board *board)
{
    for (int y = BOARD_WIDTH - 1; y >= 0; y--)
    {
        uint8_t is_full = 1;

        for (int x = 0; x < BOARD_HEIGHT; x++)
        {
            if (board->cells[x][y] == TETROMINO_EMPTY) { is_full = 0; break; }
        }

        if (is_full)
        {
            for (int last_y = y; last_y > 0; last_y--)
                for (int x = 0; x < BOARD_HEIGHT; x++)
                    board->cells[x][last_y] = board->cells[x][last_y - 1];

            for (int x = 0; x < BOARD_HEIGHT; x++)
                board->cells[x][0] = TETROMINO_EMPTY;

            y++;
        }
    }
}

static void drop_piece(GameState *game)
{
    if (try_move(&game->board, 0, 1, 0)) return;

    // landed
    clear_full_rows(&game->board);
    if (!spawn_new_piece(&game->board)) {
        game->game_over = 1;
    }
}

void game_init(GameState *game)
{
    memset(game, 0, sizeof(GameState));
    (void)spawn_new_piece(&game->board);
}

void game_reset(GameState *game)
{
    game_init(game);
}

void game_update(GameState *game)
{
    drop_piece(game);
}

void game_move_left(GameState *game)
{
    try_move(&game->board, 1, 0, 0);
}

void game_move_right(GameState *game)
{
    try_move(&game->board, -1, 0, 0);
}

void game_rotate(GameState *game)
{
    try_move(&game->board, 0, 0, 1);
}

void game_soft_drop(GameState *game)
{
    drop_piece(game);
}

void game_hard_drop(GameState *game)
{
    (void)game;     // not implemented yet
}
