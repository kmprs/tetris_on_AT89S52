#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>

#ifdef PLATFORM_MCS51
    #include <8051.h>
#endif

#include "../game/game.h"

void timer_init(void);

/* Current time in ms */
uint16_t timer_get_time_ms(void);  

/* Updates the game board used by the LED matrix */
#ifdef DPLATFORM_MCS51
    void timer_update_display(const __xdata Board*);
#else
    void timer_update_display(const Board*);
#endif


#ifdef PLATFORM_NATIVE
    void timer_update_display(const Board*);
    void timer_cleanup(void);
#endif

// DEBUG
void matrix_set(uint8_t x, uint8_t y, uint8_t color);
void matrix_clear(uint8_t color);

#endif
