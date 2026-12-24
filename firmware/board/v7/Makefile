# Program for board V7. Needs gcc-arm-none-eabi. "make" gives build/jetcu_v7.elf, .hex and .bin
root = ../../..
fw = $(root)/firmware
out ?= build
cross = arm-none-eabi-

sources = $(wildcard *.c $(fw)/app/*.c $(fw)/core/*.c $(fw)/core/profiles/*.c $(fw)/lib/*/*.c \
	$(fw)/lib/motor/port/rt1064/*.c $(fw)/lib/power/port/rt1064/*.c $(fw)/lib/mcu/rt1064/*.c)
objects = $(addprefix $(out)/,$(notdir $(sources:.c=.o)))
vpath %.c $(sort $(dir $(sources)))

cpu = -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
flags = -std=c99 -O2 -g $(cpu) -ffunction-sections -fdata-sections -fno-common -fno-tree-loop-distribute-patterns \
	-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Werror -MMD \
	-I$(fw)/lib -I$(fw)/core -I$(fw)/app -I. $(EXTRA)

all: $(out)/jetcu_v7.elf

$(out)/jetcu_v7.elf: $(objects) $(fw)/lib/mcu/rt1064/rt1064.ld
	$(cross)gcc $(cpu) -nostdlib -Wl,--gc-sections,--no-warn-rwx-segments,--print-memory-usage,-Map=$(out)/jetcu_v7.map \
		-T $(fw)/lib/mcu/rt1064/rt1064.ld $(objects) -lgcc -o $@
	$(cross)objcopy -O ihex $@ $(out)/jetcu_v7.hex
	$(cross)objcopy -O binary $@ $(out)/jetcu_v7.bin

$(out)/%.o: %.c Makefile | $(out)
	$(cross)gcc $(flags) -c $< -o $@

$(out):
	mkdir -p $@

board_pins.h: make_pins.py $(root)/hardware/v7/pins.csv
	python3 make_pins.py

clean:
	rm -rf $(out)

.PHONY: all clean
-include $(objects:.o=.d)
