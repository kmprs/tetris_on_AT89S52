#include "timer.h"
#include <8051.h>
#include <stdint.h>


#define FOSC_HZ       20000000UL
#define LED_BASE      0x8000

#define MATRIX_WIDTH  32
#define MATRIX_HEIGHT 16

#define MODULES       8
#define LEDS_PER_MODULE 8

// 8 rows * 50 FPS = 400 interrupts/second
#define TIMER_0_COUNTS  (FOSC_HZ / 12UL / 400UL)
#define TIMER_0_RELOAD  (65536UL - TIMER_0_COUNTS)
// 1 ms
#define TIMER_1_COUNTS  (FOSC_HZ / 12UL / 1000UL)
#define TIMER_1_RELOAD  (65536UL - TIMER_1_COUNTS)

// framebuffer: [row][module][column], values 0..7
// we need to define the framebuffer this way to 
// iterate over the rows faster
static XDATA volatile uint8_t frame[8][8][8];
static volatile uint8_t current_row = 0;
static volatile uint16_t current_time_ms = 0;


static void led_write(uint16_t address, uint8_t value)
{
    volatile XDATA uint8_t *ptr;
    ptr = (volatile XDATA uint8_t *)address;
    *ptr = value;
}

// Color encoding:
// D5:D4 = Red
// D3:D2 = Green
// D1:D0 = Blue

static uint8_t encode_color(uint8_t color)
{
    switch (color & 7)
    {
        case 0: return 0x00; // black
        case 1: return 0x30; // red
        case 2: return 0x0C; // green
        case 3: return 0x03; // blue
        case 4: return 0x3C; // yellow
        case 5: return 0x33; // magenta
        case 6: return 0x0F; // cyan
        case 7: return 0x3F; // white
    }

    return 0x00;
}

void matrix_set(uint8_t x, uint8_t y, uint8_t color)
{
    uint8_t module, row, column;

    if (x >= MATRIX_WIDTH || y >= MATRIX_HEIGHT)
        return;

    module = ((y >> 3) << 2) | (x >> 3);
    row = y & 7;
    column = x & 7;
    frame[row][module][column] = encode_color(color);
}

void matrix_clear(uint8_t color)
{
    uint8_t row, module, column;
    uint8_t encoded_color = encode_color(color);

    for (row = 0; row < 8; row++)
        for (module = 0; module < 8; module++)
            for (column = 0; column < 8; column++)
                frame[row][module][column] = encoded_color;
}

#pragma save
#pragma nooverlay
static void display_row(uint8_t row)
{
    XDATA uint8_t* src = &frame[row][0][0];
    XDATA volatile uint8_t* destination;
    uint8_t module, column;

    // deactivate all rows
    for (module = 0; module < MODULES; module++)
        // see data sheet/ lecture slides
        *(XDATA volatile uint8_t *)(LED_BASE + ((uint16_t)module << 4) + 8) = 0x00;

    // load column data for this row
    destination = (XDATA volatile uint8_t *)(LED_BASE);
    for (module = 0; module < MODULES; module++)
    {
        destination[0] = src[0];
        destination[1] = src[1];
        destination[2] = src[2];
        destination[3] = src[3];
        destination[4] = src[4];
        destination[5] = src[5];
        destination[6] = src[6];
        destination[7] = src[7];

        src += 8;// next module 8 bytes in frame
        destination += 16; // next module 16-byte register block
    }

    // activate this row
    for (module = 0; module < MODULES; module++)
    {
        // enable (bit 3), row number (bit 0..2)
        *(XDATA volatile uint8_t *)(LED_BASE + ((uint16_t)module << 4) + 8) = 0x08 | row;
    }
}
#pragma restore

// timer 0 ISR
void timer0_isr(void) __interrupt(1)
{
    // reload timer
    TH0 = (uint8_t)(TIMER_0_RELOAD >> 8);
    TL0 = (uint8_t)(TIMER_0_RELOAD & 0xFF);

    display_row(current_row);
    current_row++;
    if (current_row >= 8)
        current_row = 0;
}

// timer 1: count ms
void timer1_isr(void) __interrupt (3)
{
    // reload timer for approximately 1 ms
    // f_osc = 20 * 10^6
    // f_timer = f_osc / 12
    // f_timer = ~1.666.666
    // N = f_timer * target_period = 1.666.666 * 0.001 
    //   = ~1667
    // reload (16 bit timer): 
    //   65536 - 1667 
    TH1 = 0xF9;
    TL1 = 0x7D;

    current_time_ms++;
}

// timer initialization
void timer0_init(void)
{
    TMOD &= 0xF0;
    TMOD |= 0x01;

    TH0 = (uint8_t)(TIMER_0_RELOAD >> 8);
    TL0 = (uint8_t)TIMER_0_RELOAD;

    ET0 = 1;
    TR0 = 1;
}

void timer1_init(void)
{
    TMOD &= 0x0F;
    TMOD |= 0x10;

    TH1 = (uint8_t)(TIMER_1_RELOAD >> 8);
    TL1 = (uint8_t)TIMER_1_RELOAD;

    ET1 = 1;
    TR1 = 1;
}

void timer_init(void)
{
    timer0_init();
    timer1_init();

    PT1 = 1; // timer 1 should receive priority
    EA = 1;
}

uint16_t timer_get_time_ms(void)
{
    uint16_t result;
    __bit old_ea = EA;

    EA = 0;
    result = current_time_ms;
    EA = old_ea;

    return result;
}

void timer_update_display(const XDATA Board *board)
{
    uint8_t x, y;

    for (y = 0; y < MATRIX_HEIGHT; y++)
    {
        for (x = 0; x < MATRIX_WIDTH; x++)
        {
            matrix_set(x, y, board->cells[y][x]);
        }
    }
}
