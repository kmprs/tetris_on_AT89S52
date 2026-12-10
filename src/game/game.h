#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#define BOARD_WIDTH  32
#define BOARD_HEIGHT 16

// x is facing downward, y sideways
typedef struct {
    uint8_t cells[BOARD_HEIGHT][BOARD_WIDTH];
} Board;

typedef struct {
    Board board;
    uint16_t score; // only relevant later 
    uint8_t game_over;
} GameState;

/** initializes game. */
void game_init(GameState *game);

/** resets the game. */
void game_reset(GameState *game);

/** 
 * game logic: applies gravity, collision checks, 
 * spawns new pieces, etc....
 **/
void game_update(GameState *game);

/* moves the the active piece left */
void game_move_left(GameState *game);

/* moves the the active piece right */
void game_move_right(GameState *game);

/* rotates the active piece clockwise */
void game_rotate(GameState *game);

/**
 * moves the active piece down one cell 
 * and locks it if necessary 
 **/
void game_soft_drop(GameState *game);

/** 
 * moves the active piece down to the 
 * lowest possible position and locks it 
 **/
void game_hard_drop(GameState *game);

#endif
