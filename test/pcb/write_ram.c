#include <8051.h>

#define RAM_SIZE 16384 //16kB
#define DATA_WRITE_PIN P3_6
#define DATA_READ_PIN P3_7
#define AD_PIN1 P2_0
#define AD_PIN2 P2_1
#define SET_RAM_WRITE_MODE() do { AD_PIN1 = 0; AD_PIN2 = 0; } while(0)
#define SET_RAM_READ_MODE() do { AD_PIN1 = 0; AD_PIN2 = 0; } while(0)
#define SET_LED_MATRIX_WRITE_MODE_1() do { AD_PIN1 = 1; AD_PIN2 = 1; } while(0)
#define SET_LED_MATRIX_WRITE_MODE_2() do { AD_PIN1 = 1; AD_PIN2 = 0; } while(0)


void fill_ram(unsigned char);
void read_ram(void);


void main(void)
{
    while (1)
    {
        // write into ram
        SET_RAM_WRITE_MODE();
        fill_ram(0x00);

        // read from ram
        SET_RAM_READ_MODE();
        read_ram();
    }
}


void fill_ram(unsigned char value)
{
    __xdata unsigned char *ram = (__xdata unsigned char *)0x0000;
    for (unsigned int i = 0; i < RAM_SIZE; i++)
    {
        ram[i] = value;
    }
}


void read_ram(void)
{
    __xdata unsigned char *ram = (__xdata unsigned char *)0x0000;
    for (unsigned int i = 0; i < RAM_SIZE; i++)
    {
        unsigned char value = ram[i];
    }
}

