CC = sdcc

CFLAGS = -mmcs51 --model-small -Iinclude
LDFLAGS = --xram-loc 0x0000 --xram-size 0x2000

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

TEST_SRC = test/pcb/$(TARGET).c

ifeq ($(TARGET),main)
    SRC = $(APP_SRC)
else
    SRC = $(TEST_SRC)
endif

OBJ = $(patsubst %.c,$(BUILD)/%.rel,$(SRC))

# Platform-specific commands
ifeq ($(OS),Windows_NT)
    MKDIR = if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
    RM = rmdir /S /Q build 2>NUL
    EXE = .exe
else
    MKDIR = mkdir -p $(dir $@)
    RM = rm -rf build
    EXE =
endif

.PHONY: all clean flash

all: $(BUILD).ihx

$(BUILD).ihx: $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD)/%.rel: %.c
	$(MKDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	$(RM)

flash: $(BUILD).ihx
	$(AVRDUDE) -p $(MCU) -c $(PROGRAMMER) \
		-U flash:w:$<:i
