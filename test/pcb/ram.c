#include <8051.h>
#include <stdint.h>

#define RAM_SIZE 8192 //16kB

volatile __xdata unsigned char *ram = (volatile __xdata unsigned char *)0x0000;
uint8_t is_equal;

void delay(void)
{
    for (volatile uint16_t i = 0; i < 50000; i++);
}

void main(void)
{
    while (1)
    {
        // write into ram
        for (unsigned int i = 0; i < RAM_SIZE; i++)
        {
            ram[i] = (unsigned char)(i % 0xFF);
        }

        // read from ram
        is_equal = 1;
        for (unsigned int i = 0; i < RAM_SIZE; i++)
        {
            unsigned char c = (unsigned char)(i % 0xFF);
            unsigned char value = ram[i];
            if (c != value)
            {
                is_equal = 0;
                break;
            }
        }
        if (is_equal)
        {
            P3_1 = 1; // green
            P3_5 = 0; // red
        } else
        {
            P3_1 = 1;
            P3_5 = 1;
        }
        delay();

        // reset status LEDs
        P3_1 = 1;
        P3_5 = 1;
        delay();
    }
}

