#include "input.h"
#include <8052.h>

static volatile uint8_t keycode = 0; //the code of the pressed key
static volatile uint8_t new_key = 0; // flag whether a new code is present
static volatile int8_t discard = 0; // counter for next two keys, send after button release

void input_init(void)
{
    P3_0 = 1; //Port active
    SCON = 0xD0; //Serial Control Register of UART in mode 3 and receive on
    //REN = 1; activate serial reception not necessary?

    ES = 1; //Serial interrupt active
    EA = 1; // all interrupts active
    RI = 0; // Receive interrupt reset
    TI = 0; // transmit interrupt reset

    T2CON = 0x00; //Timer 2 reset
    RCAP2H = 0xFF; // High bits for baud rate
    RCAP2L = 0xCE; // Low bits for baud rate
    TH2 = RCAP2H; //set high bit in timer register  
    TL2 = RCAP2L; // set low bit in timer register
    T2CON = 0x24; //Timer 2 start and in uart receive mode
    
    keycode = 0; 
    new_key = 0;
    
}

static uint8_t check_parity(uint8_t serial, uint8_t parity)
{
    for (uint8_t i = 0; i <8; i++)
    {
        parity ^= (serial & 1); //logical and the ones in data, if uneven will be 1
        serial >>= 1; //shift bits one to right, throwing lowest bit out
    }
    return parity;
}


void keyboard_isr(void) __interrupt(4)
{
    if (RI == 1) 
    {
        uint8_t serial = SBUF; 
        uint8_t parity = RB8; //ninth parity bit
        
        RI = 0;

        if (discard > 0 || serial > 0x76)
        {
            discard =- 1;
            return;
        }

        if (!duplicate && (serial, parity))
        {
            keycode = serial;
            new_key = 1;
            discard = 2;
        }
        
    }
    
    if (TI == 1) 
    {
        TI = 0;
    }
    
}

uint8_t keyboard_new(void)
{
    return new_key;
}

InputEvent input_poll()
{
    new_key = 0;
    switch(keycode)
    {
        case 0x1C:
            return INPUT_EVENT_LEFT;
        case 0x23:
            return INPUT_EVENT_RIGHT;
        case 0x1D:
            return INPUT_EVENT_ROTATE;
        case 0x1B:
            return INPUT_EVENT_SOFT_DROP;
        case 0x29:
            return INPUT_EVENT_HARD_DROP;
        case 0x76:
            return INPUT_EVENT_RESTART;
        default:
            return INPUT_EVENT_NO_EVENT;
    }
     
}
