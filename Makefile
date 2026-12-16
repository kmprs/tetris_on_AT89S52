PLATFORM ?= mcs51
TARGET ?= main
BUILD = build/$(PLATFORM)/$(TARGET)


ifeq ($(PLATFORM),mcs51)

    CC = sdcc
    CFLAGS = -mmcs51 --model-small -Iinclude -DPLATFORM_MCS51
    LDFLAGS = --code-size 0x2000 --iram-size 0x100 --xram-loc 0x0000 --xram-size 0x1E00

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

    OBJ = $(patsubst %.c,$(BUILD)/obj/%.o,$(SRC))
    OUTPUT = $(BUILD)/$(TARGET)

else
    $(error Unknown platform: $(PLATFORM))
endif

.PHONY: all clean flash
.DELETE_ON_ERROR:

all: $(OUTPUT)

$(OBJ): $(HEADERS) Makefile

ifeq ($(PLATFORM),mcs51)

$(BUILD)/%.rel: %.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OUTPUT): $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

# Builds first; if the build fails, nothing is flashed
flash: $(OUTPUT)
	avrdude -p 89s52 -c usbasp -U flash:w:$(OUTPUT):i

else

$(BUILD)/obj/%.o: %.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OUTPUT): $(OBJ)
	mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

flash:
	$(error Flashing is only supported on mcs51)

endif

clean:
	rm -rf build
