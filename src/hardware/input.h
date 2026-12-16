#ifndef INPUT_H
#define INPUT_H

#ifdef PLATFORM_MCS51
    #include <8051.h>
#endif 

#include <stdint.h>

#ifdef PLATFORM_MCS51
    void keyboard_isr(void) __interrupt(4);
    uint8_t keyboard_new(void);
#endif 


typedef enum {
    INPUT_EVENT_LEFT      = 0,
    INPUT_EVENT_RIGHT     = 1,
    INPUT_EVENT_ROTATE    = 2,
    INPUT_EVENT_SOFT_DROP = 3,
    INPUT_EVENT_HARD_DROP = 4,
    INPUT_EVENT_RESTART   = 5,
    INPUT_EVENT_NO_EVENT  = 6,
    INPUT_EVENT_ENTER  = 7,
} InputEvent;


/* sets up external (keyboard) interrupt */
void input_init(void);
InputEvent input_poll(void);

#endif
