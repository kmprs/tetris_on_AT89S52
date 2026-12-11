PLATFORM ?= mcs51
TARGET ?= main
BUILD = build/$(PLATFORM)/$(TARGET)

ifeq ($(PLATFORM),mcs51)

    CC = sdcc
    CFLAGS = -mmcs51 --model-small -Iinclude -DPLATFORM_MCS51
    LDFLAGS = --xram-loc 0x0000 --xram-size 0x2000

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
    OUTPUT = $(BUILD).ihx

else ifeq ($(PLATFORM),native)

    CC = clang
    CFLAGS = -std=c11 -Wall -Wextra -Iinclude -DPLATFORM_NATIVE
    LDFLAGS =

    SRC = \
        src/main.c \
        src/game/game.c \
        src/native/input.c \
        src/native/timer.c

    BUILD_DIR = $(BUILD)/obj
    OBJ = $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRC))
    OUTPUT = $(BUILD)/$(TARGET)

else
    $(error Unknown platform: $(PLATFORM))
endif

.PHONY: all clean flash

all: $(OUTPUT)

# MCS51 compilation
$(BUILD)/%.rel: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD).ihx: $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

# Native compilation
$(BUILD_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/$(TARGET): $(OBJ)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

clean:
	rm -rf build

flash:
ifeq ($(PLATFORM),mcs51)
	avrdude -p 89s52 -c usbasp -U flash:w:$(OUTPUT):i
else
	$(error Flashing is only supported on mcs51)
endif
