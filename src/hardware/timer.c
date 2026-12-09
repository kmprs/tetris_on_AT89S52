#include "timer.h"
#include <8051.h>
#include <stdint.h>


#define FOSC_HZ       20000000UL
#define LED_BASE      0x8000

#define MATRIX_WIDTH  32
#define MATRIX_HEIGHT 16

#define MODULES       8
#define LEDS_PER_MODULE 8

// 8 rows * 60 FPS = 400 interrupts/second
#define TIMER_0_COUNTS  (FOSC_HZ / 12UL / 400UL)
#define TIMER_0_RELOAD  (65536UL - TIMER_0_COUNTS)
// 1 ms
#define TIMER_1_COUNTS  (FOSC_HZ / 12UL / 400UL)
#define TIMER_1_RELOAD  (65536UL - TIMER_0_COUNTS)

// framebuffer: image[x][y], values 0..7
static __xdata volatile uint8_t image[32][16];
static volatile uint8_t current_row = 0;
static volatile uint16_t current_time_ms = 0;


static void led_write(uint16_t address, uint8_t value)
{
    volatile __xdata uint8_t *ptr;
    ptr = (volatile __xdata uint8_t *)address;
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
        case 0: return 0x00; // Black
        case 1: return 0x30; // Red
        case 2: return 0x0C; // Green
        case 3: return 0x03; // Blue
        case 4: return 0x3C; // Yellow
        case 5: return 0x33; // Magenta
        case 6: return 0x0F; // Cyan
        case 7: return 0x3F; // White
    }

    return 0x00;
}

void matrix_set(uint8_t x, uint8_t y, uint8_t color)
{
    if (x >= MATRIX_WIDTH || y >= MATRIX_HEIGHT)
        return;

    image[x][y] = color & 7;
}

void matrix_clear(uint8_t color)
{
    uint8_t x, y;

    for (x = 0; x < MATRIX_WIDTH; x++)
    {
        for (y = 0; y < MATRIX_HEIGHT; y++)
        {
            image[x][y] = color & 7;
        }
    }
}

static void display_row(uint8_t row)
{
    uint8_t module;
    uint8_t col;

    uint8_t x, y;
    uint8_t color;

    uint16_t base;

    // all modules
    for (module = 0; module < MODULES; module++)
    {
        base = LED_BASE + ((uint16_t)module * 16);
        for (col = 0; col < LEDS_PER_MODULE; col++)
        {
            // module arrangement:
            //  0  1  2  3
            //  4  5  6  7

            x = ((module % 4) * 8) + col;
            y = ((module / 4) * 8) + row;

            color = image[x][y];

            led_write(base + col, encode_color(color));
        }
    }

    // enable selected row on every module
    for (module = 0; module < MODULES; module++)
    {
        base = LED_BASE + ((uint16_t)module * 16);

        // D3 = enable; D2:D0 = row number
        led_write(base + 8, 0x08 | (row & 0x07));
    }
}

// timer 0 ISR
void timer0_isr(void) __interrupt(1)
{
    static uint8_t divider = 0;
    // reload timer
    TH0 = (uint8_t)(TIMER_0_RELOAD >> 8);
    TL0 = (uint8_t)(TIMER_0_RELOAD & 0xFF);

    display_row(current_row);
    current_row++;
    if (current_row >= 8)
        current_row = 0;

    divider++;
    if (divider >= 60)
    {
        divider = 0;
        P3_1 = !P3_1;
    }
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
    if (current_time_ms % 200 == 199){
        P3_1 = !P3_1;
    }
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

void timer_update_display(const __xdata Board *board)
{
    uint8_t x, y;

    for (y = 0; y < MATRIX_HEIGHT; y++)
    {
        for (x = 0; x < MATRIX_WIDTH; x++)
        {
            image[x][y] = board->cells[y][x] & 7;
        }
    }
}
