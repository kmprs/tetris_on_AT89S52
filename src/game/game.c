#include "game.h"
#include <stdint.h>
#include <string.h>


void game_init(GameState *game)
{
    memset(game, 0, sizeof(GameState));
}

void game_reset(GameState *game)
{
}

void game_update(GameState *game)
{
    static uint8_t k = 0;
    for (uint8_t y = 0; y < BOARD_HEIGHT; y++)
    {
        for (uint8_t x = 0; x < BOARD_WIDTH; x++)
        {
            game->board.cells[y][x] = (y + x + k) % 2;
        }
    }
    k++;
}

void game_move_left(GameState *game)
{
}

void game_move_right(GameState *game)
{
}

void game_rotate(GameState *game)
{
}

void game_soft_drop(GameState *game)
{
}

void game_hard_drop(GameState *game)
{
}

