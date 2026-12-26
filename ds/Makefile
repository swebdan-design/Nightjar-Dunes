# Builds nightjar-dunes.nds with BlocksDS (https://blocksds.skylyrac.net)
BLOCKSDS ?= /opt/blocksds/core
WONDERFUL_TOOLCHAIN ?= /opt/wonderful
CC := $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-gcc
export BLOCKSDS
export WONDERFUL_TOOLCHAIN
ROM := nightjar-dunes.nds
ELF := build/arm9.elf
ARM7 := $(BLOCKSDS)/sys/arm7/main_core/arm7_minimal.elf
SRC := $(wildcard arm9/*.c)
OBJ := $(SRC:arm9/%.c=build/%.o)
FLAGS := -mthumb -mcpu=arm946e-s+nofp -specs=$(BLOCKSDS)/sys/crts/ds_arm9.specs
CFLAGS := $(FLAGS) -O2 -std=gnu11 -Wall -Wno-misleading-indentation -Wno-parentheses -ffunction-sections -fdata-sections -fsingle-precision-constant -Wdouble-promotion -D__NDS__ -D__BLOCKSDS__ -DARM9 -I$(BLOCKSDS)/libs/libnds/include $(EXTRA)

$(ROM): $(ELF) icon.bmp
	$(BLOCKSDS)/tools/ndstool/ndstool -c $@ -7 $(ARM7) -9 $(ELF) -b icon.bmp "Nightjar Dunes;Off-road at night;Synth Centric"
$(ELF): $(OBJ)
	$(CC) -o $@ $^ $(FLAGS) -L$(BLOCKSDS)/libs/libnds/lib -Wl,--gc-sections -Wl,-Map,build/arm9.map -Wl,--start-group -lnds9 -lm -lc -Wl,--end-group
build/%.o: arm9/%.c arm9/game.h arm9/art.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c -o $@ $<
test: ; rm -rf build && $(MAKE) EXTRA=-DPROBE ROM=nightjar-dunes-test.nds
clean:
	rm -rf build $(ROM)
.PHONY: clean test
