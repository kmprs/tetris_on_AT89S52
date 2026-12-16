#include "../hardware/input.h"

#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>


static struct termios original_termios;
static int original_flags;
static int initialized = 0;

static uint8_t escape_state = 0;

static void input_restore(void) {
    if (!initialized) return;

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
    fcntl(STDIN_FILENO, F_SETFL, original_flags);

    initialized = 0;
}

void input_init(void) {
    if (initialized) return;
    if (!isatty(STDIN_FILENO)) return;
    if (tcgetattr(STDIN_FILENO, &original_termios) == -1)
        return;
    original_flags = fcntl(STDIN_FILENO, F_GETFL);
    if (original_flags == -1)
        return;

    struct termios raw = original_termios;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_iflag &= ~(IXON | ICRNL);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
        return;

    if (fcntl(STDIN_FILENO, F_SETFL, original_flags | O_NONBLOCK) == -1) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
        return;
    }

    initialized = 1;
    atexit(input_restore);
}

static InputEvent map_key(char key) {
    switch (key) {
        case 'a':
        case 'A':
            return INPUT_EVENT_LEFT;

        case 'd':
        case 'D':
            return INPUT_EVENT_RIGHT;

        case 'w':
        case 'W':
            return INPUT_EVENT_ROTATE;

        case 's':
        case 'S':
            return INPUT_EVENT_SOFT_DROP;

        case ' ':
            return INPUT_EVENT_HARD_DROP;

        case 'r':
        case 'R':
            return INPUT_EVENT_RESTART;

        case '\n':
        case '\r':
            return INPUT_EVENT_ENTER;

        default:
            return INPUT_EVENT_NO_EVENT;
    }
}

InputEvent input_poll(void) {
    if (!initialized)
        return INPUT_EVENT_NO_EVENT;

    char c;

    while (read(STDIN_FILENO, &c, 1) == 1) {
        if (escape_state == 1) {
            escape_state = (c == '[') ? 2 : 0;
            continue;
        }

        if (escape_state == 2) {
            escape_state = 0;

            switch (c) {
                case 'A': return INPUT_EVENT_ROTATE;
                case 'B': return INPUT_EVENT_SOFT_DROP;
                case 'C': return INPUT_EVENT_RIGHT;
                case 'D': return INPUT_EVENT_LEFT;
                default: continue;
            }
        }

        if (c == '\033') {
            escape_state = 1;
            continue;
        }

        InputEvent event = map_key(c);

        if (event != INPUT_EVENT_NO_EVENT)
            return event;
    }

    return INPUT_EVENT_NO_EVENT;
}
