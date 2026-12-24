# Program for board V7. Needs gcc-arm-none-eabi and python3. "make" gives in build/:
#   jetcu_v7.ecu              for an update from the station
#   jetcu_v7.hex, .elf        loader and program, for a programmer at J801
root = ../../..
fw = $(root)/firmware
mcu = $(fw)/lib/mcu/rt1064
out ?= build
cross = arm-none-eabi-
# Date and number of the last commit; + means that something was changed after it
version ?= $(shell cd $(root) && git log -1 --date=format:%Y-%m-%d --format='%cd %h' 2>/dev/null || echo unknown)$(shell \
	cd $(root) && git diff --quiet HEAD 2>/dev/null || echo +)

sources = $(wildcard *.c $(fw)/app/*.c $(fw)/core/*.c $(fw)/core/profiles/*.c $(fw)/lib/*/*.c \
	$(fw)/lib/motor/port/rt1064/*.c $(fw)/lib/power/port/rt1064/*.c $(mcu)/*.c) $(fw)/lib/update/port/rt1064/jl_update_rt1064.c
objects = $(addprefix $(out)/,$(notdir $(sources:.c=.o)))
loader = $(addprefix $(out)/,loader.o jl_update_rt1064.o jl_update.o jl_rt_start.o jl_rt_system.o jl_rt_flash.o)
vpath %.c $(sort $(dir $(sources)))

cpu = -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
flags = -std=c99 -O2 -g $(cpu) -ffunction-sections -fdata-sections -fno-common -fno-tree-loop-distribute-patterns \
	-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Werror -MMD \
	-I$(fw)/lib -I$(fw)/core -I$(fw)/app -I. $(EXTRA)
link = $(cross)gcc $(cpu) -nostdlib -Wl,--gc-sections,--no-warn-rwx-segments,--print-memory-usage -L $(mcu)

all: $(out)/jetcu_v7.elf

# The program alone, then with size and check value in its head, then the loader and the program in one file
$(out)/jetcu_v7.elf: $(out)/program.elf $(out)/loader.elf $(fw)/lib/update/image.py
	$(cross)objcopy -O binary $< $(out)/program.raw
	python3 $(fw)/lib/update/image.py $(out)/program.raw $(out)/jetcu_v7.ecu $(out)/head.bin
	$(cross)objcopy --update-section .head=$(out)/head.bin $< $@
	$(cross)objcopy -O ihex $@ $(out)/program.hex
	$(cross)objcopy -O ihex $(out)/loader.elf $(out)/loader.hex
	grep -vh -e '^:00000001FF' -e '^:0400000[35]' $(out)/loader.hex > $(out)/jetcu_v7.hex
	grep -v '^:0400000[35]' $(out)/program.hex >> $(out)/jetcu_v7.hex

$(out)/program.elf: $(objects) $(mcu)/rt1064_slot.ld $(mcu)/rt1064_sections.ld
	$(link) -Wl,-Map=$(out)/jetcu_v7.map -T rt1064_slot.ld $(objects) -lgcc -o $@

$(out)/loader.elf: $(loader) $(mcu)/rt1064_loader.ld $(mcu)/rt1064_sections.ld
	$(link) -Wl,-Map=$(out)/loader.map -T rt1064_loader.ld $(loader) -lgcc -o $@

$(out)/%.o: %.c Makefile | $(out)
	$(cross)gcc $(flags) -c $< -o $@

$(out)/loader.o: $(fw)/lib/update/port/rt1064/loader.c Makefile | $(out)
	$(cross)gcc $(flags) -c $< -o $@

# Compiled again whenever the version is another one
$(out)/image.o: flags += -DBUILD='"$(version)"'
$(out)/image.o: $(out)/version
$(out)/version: always | $(out)
	@echo '$(version)' | cmp -s - $@ || echo '$(version)' > $@

$(out):
	mkdir -p $@

board_pins.h: make_pins.py $(root)/hardware/v7/pins.csv
	python3 make_pins.py

clean:
	rm -rf $(out)

.PHONY: all clean always
-include $(objects:.o=.d) $(loader:.o=.d)
