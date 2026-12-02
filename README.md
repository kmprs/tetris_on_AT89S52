# Tetris on AT89S52

## Installation
Install the following toolchain on your device: 
- SDCC
- AVRDUDE

## Build
To build `src/main.c` file, run `make`. To build other targets e.g. `test/pcb/blinky.c` use `make
TARGET=blinky`. To include other targets, you need to modify the Makefile.  

## Flash
To flash the target onto the mcu, use `make TARGET={target_name} flash`. 
