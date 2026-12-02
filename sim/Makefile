# Host simulator of the master board: the firmware's game code and FreeRTOS
# kernel compiled for Linux, with the board's LCD, GPIO and Ethernet simulated.
#
#   make            build build/sim
#   make test       run the checks
#   make demo.gif   record a game (needs ffmpeg; gifsicle optional)

FW      := ../firmware
BUILD   := build
CC      ?= cc
CFLAGS  ?= -O2 -g
CFLAGS  += -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Wno-pointer-sign -Wno-sign-compare \
           -Wno-missing-field-initializers
CPPFLAGS := -Iinclude -Iport -I$(BUILD)/kernel-include -I$(FW)/src

# The firmware's kernel headers, minus its Cortex-M3 portmacro.h (portable.h
# includes "portmacro.h" from its own folder first, so it gets a copy without it)
KERNEL_HEADERS := $(filter-out portmacro.h,$(notdir $(wildcard $(FW)/FreeRTOS_include/*.h)))
KERNEL_INC     := $(addprefix $(BUILD)/kernel-include/,$(KERNEL_HEADERS))

GAME_SRC   := main.c display.c collisions.c spaceship_28x28.c vessel_25x25.c \
              $(notdir $(wildcard $(FW)/src/thread_*.c))
KERNEL_SRC := tasks.c queue.c list.c heap_3.c
SIM_SRC    := sim.c scenarios.c hw_lcd.c hw_board.c port/port.c

OBJS := $(addprefix $(BUILD)/game/,$(GAME_SRC:.c=.o)) \
        $(addprefix $(BUILD)/kernel/,$(KERNEL_SRC:.c=.o)) \
        $(addprefix $(BUILD)/,$(SIM_SRC:.c=.o))

TESTS := bullet_speed restart_hold_fire respawn_delay
SOAK_SEEDS := 1 2 3 4 5

.PHONY: all test fingerprint clean

all: $(BUILD)/sim

$(BUILD)/sim: $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/kernel-include/%.h: $(FW)/FreeRTOS_include/%.h
	@mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/game/main.o: CPPFLAGS += -Dmain=game_main

$(BUILD)/game/%.o: $(FW)/src/%.c $(KERNEL_INC)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel/%.o: $(FW)/FreeRTOS_src/%.c $(KERNEL_INC)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.c $(KERNEL_INC) sim.h
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test: $(BUILD)/sim
	@fail=0; \
	for t in $(TESTS); do $(BUILD)/sim $$t || fail=1; done; \
	for s in $(SOAK_SEEDS); do $(BUILD)/sim soak --seed $$s || fail=1; done; \
	exit $$fail

# Fingerprint of a whole game: identical before and after a pure refactoring
fingerprint: $(BUILD)/sim
	@$(BUILD)/sim demo --seed 1 2>&1 | grep -o 'trace [0-9a-f]*'

demo.gif: $(BUILD)/sim
	./make_demo_gif.sh $@

clean:
	rm -rf $(BUILD)
