
#define _POSIX_C_SOURCE 200809L

#include "../hardware/timer.h"

#include <stdint.h>
#include <stdio.h>
#include <time.h>

#define MATRIX_WIDTH  32
#define MATRIX_HEIGHT 16

static struct timespec start_time;

static const char *colors[] = {
    "\033[40m", // Black
    "\033[41m", // Red
    "\033[42m", // Green
    "\033[44m", // Blue
    "\033[43m", // Yellow
    "\033[45m", // Magenta
    "\033[46m", // Cyan
    "\033[47m"  // White
};

void timer_init(void)
{
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    // Clear terminal once and hide cursor
    printf("\033[2J\033[H\033[?25l");
    fflush(stdout);
}

uint16_t timer_get_time_ms(void)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);

    uint64_t elapsed =
        (uint64_t)(now.tv_sec - start_time.tv_sec) * 1000 +
        (now.tv_nsec - start_time.tv_nsec) / 1000000;

    return (uint16_t)elapsed;
}

void timer_update_display(const Board *board)
{
    // Move cursor to top-left
    printf("\033[H");

    for (uint8_t y = 0; y < MATRIX_HEIGHT; y++)
    {
        for (uint8_t x = 0; x < MATRIX_WIDTH; x++)
        {
            uint8_t color = board->cells[y][x] & 7;

            printf("%s  ", colors[color]);
        }

        // Reset colors and clear remainder of line
        printf("\033[0m\033[K\n");
    }

    fflush(stdout);
}

void timer_cleanup(void)
{
    printf("\033[0m\033[?25h\n");
    fflush(stdout);
}
