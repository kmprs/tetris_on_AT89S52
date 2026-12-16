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


int main(void)
{
    XDATA GameState game;
    uint16_t last_gravity_time = 0;
    uint16_t current_time = 0; 
 
    timer_init();
    input_init();
    game_init(&game);
 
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
        } else 
        {
            game_reset(&game);
            last_gravity_time = timer_get_time_ms();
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
    if (!keyboard_new)
    {
        return;
    }
    InputEvent event = input_poll(keyboard_read());

    switch (event) {
        case INPUT_EVENT_LEFT:
            game_move_left(game);
            break;

        case INPUT_EVENT_RIGHT:
            game_move_right(game);
            break;

        case INPUT_EVENT_ROTATE:
            game_rotate(game);
            break;

        case INPUT_EVENT_SOFT_DROP:
            game_soft_drop(game);
            break;

        case INPUT_EVENT_HARD_DROP:
            game_hard_drop(game);
            break;

        case INPUT_EVENT_RESTART:
            if (game->game_over) {
                game_reset(game);
            }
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

/** Determines whether a specific amount has passed */
static uint8_t every_ms(uint16_t *last, uint16_t period)
{
    if ((uint16_t)(timer_get_time_ms() - *last) >= period)
    {
        *last += period;
        return 1;
    }
    return 0;
}
