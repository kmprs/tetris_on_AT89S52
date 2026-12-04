#include <8051.h>
#include <stdint.h>


volatile uint16_t timer_ticks = 0;

/** timer interrupt service routine: 
 *  each ms a counter is incremented until it reaches 
 *  500 -> LED blinks every 0,5s 
 */
void timer0_isr(void) __interrupt (1)
{
    // reload timer for approximately 1 ms
    // f_osc = 20 * 10^6
    // f_timer = f_osc / 12
    // f_timer = ~1.666.666
    // N = f_timer * target_period = 1.666.666 * 0.001 
    //   = ~1667
    // reload (16 bit timer): 
    //   65536 - 1667 
    TH0 = 0xF9;
    TL0 = 0x7D;

    timer_ticks++;
}

void main(void)
{
    // timer 0, mode 1 (16-bit)
    TMOD = (TMOD & 0xF0) | 0x01;

    // initial timer value
    TH0 = 0xF9;
    TL0 = 0x7D;

    // enable global interupts and timer 0 interrupt
    ET0 = 1;
    EA = 1;

    // start Timer 0
    TR0 = 1;

    while (1){
        if (timer_ticks >= 500)
        {
            // deactivate interrupts from timer 0 to 
            // prevent race conditions
            EA = 0;
            timer_ticks = 0;
            EA = 1;

            P3_1 = !P3_1;
        }
    }
}

