#include <8051.h>
#include <stdint.h>
#include "game/game.h"
#include "hardware/input.h"
#include "hardware/timer.h"


#define GAME_UPDATE_PERIOD_MS 667 // period per game update: 1/(1.5hz/1000ms)


static void process_input(GameState *game);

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

static void test_led_matrix(void)
{
    uint8_t color;
    uint8_t x, y;
    uint16_t current_time = timer_get_time_ms();

    while (1)
    {
    // *(__xdata volatile uint8_t *)0x8000 = 0x30;   // x: 0, y: 0: red; 
    // *(__xdata volatile uint8_t *)0x8001 = 0x0c;   // x: 0, y: 1: green; 
    // *(__xdata volatile uint8_t *)0x8003 = 0x03;   // x: 0, y: 3: blue; 
    // *(__xdata volatile uint8_t *)0x8008 = 0x08;
    // delay_ms(2);
        // Test all 8 colors
        for (color = 0; color < 8; color++)
        {
            matrix_clear(color);
            delay_ms(200);
        }

//        // Test individual rows
//        for (y = 0; y < 16; y++)
//        {
//            P3_1 = 1;
//            matrix_clear(0);
//
//            for (x = 0; x < 32; x++)
//                matrix_set(x, y, 7);
//
//            delay_ms(250);
//        }
//
//        // Test individual columns
//        for (x = 0; x < 32; x++)
//        {
//            P3_1 = 0;
//            matrix_clear(0);
//
//            for (y = 0; y < 16; y++)
//                matrix_set(x, y, 7);
//
//            delay_ms(150);
//        }
//
//        // Checkerboard
//        matrix_clear(0);
//
//        for (y = 0; y < 16; y++)
//        {
//            P3_1 = 1;
//            for (x = 0; x < 32; x++)
//            {
//                if ((x + y) % 2 == 0)
//                    matrix_set(x, y, 7);
//            }
//        }
//
//        delay_ms(2000);
    }
}

int main(void)
{
//     __xdata GameState game;
//     uint16_t last_gravity_time = 0;
//     uint16_t current_time = 0; 
// 
    timer_init();
//     input_init();
//     game_init(&game);

//    while (1) 
//    {
//        process_input(&game);
//        if (!game.game_over) 
//        {
//            current_time = timer_get_time_ms();
//            if ((uint16_t)(current_time - last_gravity_time) >= GAME_UPDATE_PERIOD_MS) 
//            {
//                game_update(&game);
//                last_gravity_time = current_time;
//            }
//        } else 
//        {
//            game_reset(&game);
//            last_gravity_time = timer_get_time_ms();
//        }
//
//        // hardware game state update
//        timer_update_display(&game.board);
//
//    }
    test_led_matrix();
    return 0;
}


static void process_input(GameState *game)
{
    InputEvent event = input_poll();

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

