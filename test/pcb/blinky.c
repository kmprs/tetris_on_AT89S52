#include <8051.h>

void delay(void)
{
    unsigned int i;
    for (i = 0; i < 50000; i++);
}

void main(void)
{
    while (1)
    {
        P3_1 = 1;
        P3_5 = 0;
        delay();

        P3_1 = 0;
        P3_5 = 1;
        delay();
    }
}
