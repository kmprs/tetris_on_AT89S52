CC = sdcc

MCU = -mmcs51
MODEL = --model-small

CFLAGS = $(MCU) $(MODEL) -Iinclude

TARGET = build/main

SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c,build/%.rel,$(SRC))

.PHONY: all clean

all: $(TARGET).ihx

$(TARGET).ihx: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

build/%.rel: src/%.c | build
	$(CC) $(CFLAGS) -c -o $@ $<

build:
	mkdir -p build

clean:
	rm -rf build
