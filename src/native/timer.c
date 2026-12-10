#define _POSIX_C_SOURCE 200809L

#include "../hardware/timer.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MATRIX_WIDTH  32
#define MATRIX_HEIGHT 16

#define VIEW_ROWS MATRIX_WIDTH
#define VIEW_COLS MATRIX_HEIGHT
#define CELL_W    1

static struct timespec start_time;

// Your cell colour index (0..7) -> ANSI colour number (0..7)
// Order: Black, Red, Green, Blue, Yellow, Magenta, Cyan, White
static const uint8_t ansi[8] = {0, 1, 2, 4, 3, 5, 6, 7};

void timer_cleanup(void);

void timer_init(void)
{
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    printf("\033[2J\033[H\033[?25l");
    fflush(stdout);

    atexit(timer_cleanup);
}

uint16_t timer_get_time_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    int64_t elapsed =
        (int64_t)(now.tv_sec - start_time.tv_sec) * 1000 +
        (int64_t)(now.tv_nsec - start_time.tv_nsec) / 1000000;

    return (uint16_t)elapsed;
}

static int cell_at(const Board *b, int r, int c)
{
    return b->cells[MATRIX_HEIGHT - 1 - c][r] & 7;
}

static void write_all(const char *p, size_t len)
{
    while (len > 0)
    {
        ssize_t w = write(STDOUT_FILENO, p, len);

        if (w > 0)
        {
            p += w;
            len -= (size_t)w;
        }
        else if (w < 0 && errno == EINTR)
        {
            continue;
        }
        else if (w < 0 && errno == EAGAIN)
        {
            usleep(1000); // terminal is busy, retry shortly
        }
        else
        {
            return;
        }
    }
}

void timer_update_display(const Board *board)
{
    static char buf[8192];
    size_t n = 0;

    // hide cursor, move home, disable autowrap
    n += sprintf(buf + n, "\033[?25l\033[H\033[?7l");

    for (int line = 0; line < VIEW_ROWS / 2; line++)
    {
        int pf = -1, pb = -1;
        for (int c = 0; c < VIEW_COLS; c++)
        {
            int top = cell_at(board, 2 * line,     c);
            int bot = cell_at(board, 2 * line + 1, c);

            if (top != pf || bot != pb)
            {
                n += sprintf(buf + n, "\033[%d;%dm", 30 + ansi[top], 40 + ansi[bot]);
                pf = top;
                pb = bot;
            }

            for (int k = 0; k < CELL_W; k++)
            {
                memcpy(buf + n, "\xE2\x96\x80", 3);   // UTF-8 for upper half block
                n += 3;
            }
        }

        n += sprintf(buf + n, "\033[0m\033[K");
        if (line < VIEW_ROWS / 2 - 1)
            n += sprintf(buf + n, "\r\n");
    }

    n += sprintf(buf + n, "\033[0m\033[?7h");
    write_all(buf, n);
}

void timer_cleanup(void)
{
    static int cleaned = 0;
    static const char seq[] = "\033[0m\033[?7h\033[?25h\r\n";

    if (cleaned) return;
    cleaned = 1;
    write_all(seq, sizeof seq - 1);
}
