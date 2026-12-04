CC = sdcc
CFLAGS = -mmcs51 --model-small -Iinclude
TARGET ?= main
BUILD = build/$(TARGET)
AVRDUDE = avrdude
MCU = 89s52
PROGRAMMER = usbasp

APP_SRC = \
    src/main.c \
    src/game/game.c \
    src/hardware/input.c \
    src/hardware/timer.c

# PCB test sources
TEST_SRC = test/pcb/$(TARGET).c

ifeq ($(TARGET),main)
    SRC = $(APP_SRC)
else
    SRC = $(TEST_SRC)
endif

OBJ = $(patsubst %.c,$(BUILD)/%.rel,$(SRC))

.PHONY: all clean flash

all: $(BUILD).ihx

$(BUILD).ihx: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD)/%.rel: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf build

flash: $(BUILD).ihx
	$(AVRDUDE) -p $(MCU) -c $(PROGRAMMER) \
		-U flash:w:$<:i
