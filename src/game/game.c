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


static uint16_t get_piece_mask(const Tetromino *piece)
{
    return piece_masks[piece->type][piece->rotation];
}


static void set_piece(Tetromino piece, Board* board)
{
    uint16_t mask = get_piece_mask(&piece);
    for(uint8_t x = 0; x < TETROMINO_SIZE; x++){
        for(uint8_t y = 0; y < TETROMINO_SIZE; y++){
            // x vertical; y horizontal
            if(mask & (1u << (15 - (x * 4 + y)))){
                board->cells[piece.x + x][piece.y + y] = piece.type;
            }
        }
    }
}

static void remove_from_board(Tetromino piece, Board *board)
{
    uint16_t mask = get_piece_mask(&piece);

    for (uint8_t x = 0; x < TETROMINO_SIZE; x++) {
        for (uint8_t y = 0; y < TETROMINO_SIZE; y++) {
            if (mask & (1u << (15 - (x * 4 + y)))) {
                board->cells[piece.x + x][piece.y + y] = TETROMINO_EMPTY;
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

/** Checks if a piece can be placed in the board */
static uint8_t can_place(Tetromino piece, const Board *board)
{
    uint16_t mask = get_piece_mask(&piece);

    for (uint8_t x = 0; x < TETROMINO_SIZE; x++) {
        for (uint8_t y = 0; y < TETROMINO_SIZE; y++) {
            if (!(mask & (1u << (15 - (x * 4 + y))))) continue;

            int bx = piece.x + x;
            int by = piece.y + y;

            if (bx < 0 || bx >= BOARD_HEIGHT) return 0;
            if (by < 0 || by >= BOARD_WIDTH) return 0;
            if (board->cells[bx][by] != TETROMINO_EMPTY) return 0;
        }
    }
    return 1;
}

static uint8_t spawn_new_piece(Board* board)
{
    active_piece.type = draw_random_tetromino_type();
    active_piece.x = 6; 
    active_piece.y = 0; 
    active_piece.rotation = ROTATION_NONE; 
    return can_place(active_piece, board);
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

static void drop_piece(Tetromino *piece, GameState* game)
{
    // avoid self-collision
    remove_from_board(*piece, &game->board);
    // create a copy and test dropping
    Tetromino moved = *piece;
    moved.y++;                 

    if (can_place(moved, &game->board)) {
        *piece = moved;
        set_piece(*piece, &game->board);
    } else {
        set_piece(*piece, &game->board);              
        clear_full_rows(&game->board);
        if(!spawn_new_piece(&game->board)){
            game->game_over = 1; 
        };
    }
}

static void rotate_piece(Tetromino* piece, Board *board)
{
    remove_from_board(*piece, board);

    Tetromino moved = *piece;
    moved.rotation = (Rotation)((moved.rotation + 1) & ROTATION_MAX_VALUE);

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
    spawn_new_piece(&game->board);
}

void game_reset(GameState *game)
{
    game_init(game);
}

void game_update(GameState *game)
{
    drop_piece(&active_piece, &game->board);
}

void game_move_left(GameState *game)
{
    remove_from_board(active_piece, &game->board);
    Tetromino moved = active_piece;
    moved.x++;                 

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
    Tetromino moved = active_piece;
    moved.x--;                 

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

