#ifdef PLATFORM_MCS51
    #include <8051.h>
    #define XDATA __xdata
#else 
    #define XDATA
#endif

#include <stdint.h>
#include "game/game.h"
#include "hardware/input.h"
#include "hardware/timer.h"


#define GAME_UPDATE_PERIOD_MS 333 // 4hz


static void process_input(GameState *game);
static void delay_ms(uint16_t duration);
static uint8_t every_ms(uint16_t *last, uint16_t period);
static void draw_tetris(uint8_t board[BOARD_HEIGHT][BOARD_WIDTH]);

static const uint8_t tetris_font[6][5] = {
    {0xF, 0x6, 0x6, 0x6, 0x6}, // T
    {0xF, 0x8, 0xE, 0x8, 0xF}, // E
    {0xF, 0x6, 0x6, 0x6, 0x6}, // T
    {0xE, 0x9, 0xE, 0xA, 0x9}, // R
    {0xF, 0x2, 0x2, 0x2, 0xF}, // I
    {0x7, 0x8, 0x6, 0x1, 0xE}  // S
};
static uint8_t start_game = 0;
static uint8_t animation_frame = 0;

static void delay_ms(uint16_t duration)
{
    uint16_t start = timer_get_time_ms();
    while ((uint16_t)(timer_get_time_ms() - start) < duration){}
}

static uint8_t every_ms(uint16_t *last, uint16_t period)
{
    if ((uint16_t)(timer_get_time_ms() - *last) >= period)
    {
        *last += period;
        return 1;
    }
    return 0;
}

int main(void)
{
    XDATA GameState game;
    game.game_over = 1;
    uint16_t last_gravity_time = 0;
    uint16_t current_time = 0; 
    static uint16_t last_animation = 0;
 
    timer_init();
    input_init();
 
    while (1) 
    {
        process_input(&game);
        if (!game.game_over) 
        {
            current_time = timer_get_time_ms();
            if ((uint16_t)(current_time - last_gravity_time) >= GAME_UPDATE_PERIOD_MS) 
            {
                game_update(&game);
                last_gravity_time = current_time;
            }
        } else if (start_game)
        {
            start_game = 0;
            game_reset(&game);
            last_gravity_time = timer_get_time_ms();
        } else {
            if (every_ms(&last_animation, 120))
            {
                draw_tetris(game.board.cells);
                timer_update_display(&game.board);
            }
        }
  
        // hardware game state update
        timer_update_display(&game.board);
  
    }

#ifdef PLATFORM_NATIVE
    timer_cleanup();
#endif
     return 0;
}


static void process_input(GameState *game)
{
    InputEvent event = input_poll();

    switch (event) {
        case INPUT_EVENT_LEFT:
            if (!game->game_over) game_move_left(game);
            break;

        case INPUT_EVENT_RIGHT:
            if (!game->game_over) game_move_right(game);
            break;

        case INPUT_EVENT_ROTATE:
            if (!game->game_over) game_rotate(game);
            break;

        case INPUT_EVENT_SOFT_DROP:
            if (!game->game_over) game_soft_drop(game);
            break;

        case INPUT_EVENT_HARD_DROP:
            if (!game->game_over) game_hard_drop(game);
            break;

        case INPUT_EVENT_RESTART:
            if (game->game_over) {
                game_reset(game);
            }
            break;

        case INPUT_EVENT_ENTER:
            start_game = 1;
            break;

        case INPUT_EVENT_NO_EVENT:
            break;

        default:
            break;
    }
}

static void delay_ms(uint16_t duration)
{
    uint16_t start = timer_get_time_ms();
    while ((uint16_t)(timer_get_time_ms() - start) < duration){}
}

/** determines whether a specific duration has passed */
static uint8_t every_ms(uint16_t *last, uint16_t period)
{
    if ((uint16_t)(timer_get_time_ms() - *last) >= period)
    {
        *last += period;
        return 1;
    }
    return 0;
}

static void draw_tetris(uint8_t board[BOARD_HEIGHT][BOARD_WIDTH])
{
    animation_frame++;
    for (uint8_t y = 0; y < BOARD_HEIGHT; y++)
    {
        for (uint8_t x = 0; x < BOARD_WIDTH; x++)
        {
            // Moving diagonal wave
            uint8_t pattern = (x + y + animation_frame) % 8;

            board[y][x] = (pattern == 0) ? 3 :
                          (pattern == 1) ? 6 : 0;
        }
    }

    for (uint8_t letter = 0; letter < 6; letter++)
    {
        for (uint8_t y = 0; y < 5; y++)
        {
            for (uint8_t x = 0; x < 4; x++)
            {
                if (tetris_font[letter][y] & (1 << (3 - x)))
                {
                    board[5 + y][1 + letter * 5 + x] = 4;
                }
            }
        }
    }
}
