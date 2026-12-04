#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>

#include "../game/game.h"

void timer_init(void);

/* Current time in ms */
uint16_t timer_get_time_ms(void);  

/* Updates the game board used by the LED matrix */
void timer_update_display(Board*);  

#endif
