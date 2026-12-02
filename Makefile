
CC = sdcc
CFLAGS = -mmcs51 --model-small -Iinclude

TARGET ?= main

SRC = $(if $(filter main,$(TARGET)),src/main.c,test/pcb/$(TARGET).c)
BUILD = build/$(TARGET)
OBJ = $(BUILD).rel

AVRDUDE = avrdude
MCU = 89S52
PROGRAMMER = avrisp
PORT = /dev/ttyACM0
BAUD = 19200

.PHONY: all clean

all: $(BUILD).ihx

$(BUILD).ihx: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ): $(SRC) | build
	$(CC) $(CFLAGS) -c -o $@ $<

build:
	mkdir -p build

clean:
	rm -rf build

flash: $(BUILD).ihx
	$(AVRDUDE) -p $(MCU) -c $(PROGRAMMER) \
		-P $(PORT) -b $(BAUD) \
		-U flash:w:$<:i
