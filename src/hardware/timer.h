#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>

#ifdef PLATFORM_MCS51
    #include <8051.h>
    #define XDATA __xdata
#else
    #define XDATA
#endif

#include "../game/game.h"


#ifdef PLATFORM_MCS51
    void timer0_isr(void) __interrupt(1);
    void timer1_isr(void) __interrupt(3);
#endif

void timer_init(void);

/* Current time in ms */
uint16_t timer_get_time_ms(void);  

/* Updates the game board used by the LED matrix */
void timer_update_display(const XDATA Board*);

#ifdef PLATFORM_NATIVE
    void timer_cleanup(void);
#endif

// DEBUG
void matrix_set(uint8_t x, uint8_t y, uint8_t color);
void matrix_clear(uint8_t color);

#endif
