# Makefile for the WCH CH32V20x (RISC-V QingKe V4B) port of MicroPython.

BOARD ?= CH32V203F8
BOARD_DIR ?= boards/$(BOARD)
BUILD ?= build-$(BOARD)

ifeq ($(wildcard $(BOARD_DIR)/mpconfigboard.mk),)
$(error Invalid BOARD specified: $(BOARD_DIR))
endif

# Use riscv-none-elf-gcc from the PATH, or the copy in ~/.local/opt.
XPACK_BIN ?= $(HOME)/.local/opt/xpack-riscv-none-elf-gcc-15.2.0-1/bin/
CROSS_COMPILE ?= $(if $(shell command -v riscv-none-elf-gcc),,$(XPACK_BIN))riscv-none-elf-

# The static-check GCC plugin needs the GMP headers, which xPack does not ship.
MICROPY_USE_COMPILER_PLUGIN ?= none

include ../../py/mkenv.mk
include $(BOARD_DIR)/mpconfigboard.mk

# The WCH EVT package (submodule "ch32v20x" of the parent project).
CH32_SDK ?= $(TOP)/../ch32v20x/EVT/EXAM/SRC
ifeq ($(wildcard $(CH32_SDK)/Peripheral/inc/ch32v20x.h),)
$(error WCH SDK not found in $(CH32_SDK); set CH32_SDK=/path/to/ch32v20x/EVT/EXAM/SRC)
endif

QSTR_DEFS = qstrdefsport.h
QSTR_GLOBAL_DEPENDENCIES = $(BOARD_DIR)/mpconfigboard.h

MICROPY_ROM_TEXT_COMPRESSION ?= 1
MICROPY_VFS_LFS2 = 1
MPY_TOOL_FLAGS += -mlongint-impl=longlong
FROZEN_MANIFEST ?= boards/manifest.py

include $(TOP)/py/py.mk
include $(TOP)/extmod/extmod.mk

WLINK ?= $(if $(shell command -v wlink),wlink,$(HOME)/.local/bin/wlink)
PORT ?= /dev/ttyUSB0

INC += -I.
INC += -I$(TOP)
INC += -I$(BUILD)
INC += -I$(BOARD_DIR)
INC += -isystem $(CH32_SDK)/Core
INC += -isystem $(CH32_SDK)/Peripheral/inc

ARCH_FLAGS = -march=rv32imac_zicsr_zifencei -mabi=ilp32
AFLAGS += $(ARCH_FLAGS)

CFLAGS += $(INC) $(ARCH_FLAGS) -D$(CH32_SERIES)
CFLAGS += -Wall -Werror -Wdouble-promotion -Wfloat-conversion -std=gnu99
CFLAGS += -fsingle-precision-constant -ffunction-sections -fdata-sections
CFLAGS += -g $(CFLAGS_EXTRA)

ifeq ($(DEBUG),1)
COPT ?= -Og
else
COPT ?= -Os -DNDEBUG
endif
CFLAGS += $(COPT)
CSUPEROPT = -O2

# Smaller prologues, except in the interpreter core and in code that runs from RAM.
CFLAGS += -msave-restore
$(BUILD)/py/vm.o $(BUILD)/py/gc.o $(BUILD)/py/map.o $(BUILD)/py/runtime.o $(BUILD)/ch32_flash.o: CFLAGS += -mno-save-restore

LDFLAGS += $(ARCH_FLAGS) -nostdlib -nostartfiles
LDFLAGS += -T$(BOARD_DIR)/memory.ld -Tch32v20x.ld
LDFLAGS += -Wl,--gc-sections -Wl,-Map=$@.map -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments

LIBS += $(shell $(CC) $(ARCH_FLAGS) -print-libgcc-file-name)

SRC_C += \
	ch32_flash.c \
	ch32_it.c \
	ch32_soc.c \
	help.c \
	machine_bitstream.c \
	machine_pin.c \
	machine_spi.c \
	main.c \
	modch32.c \
	mphalport.c \
	uart.c \

SHARED_SRC_C += \
	drivers/dht/dht.c \
	shared/libc/string0.c \
	shared/readline/readline.c \
	shared/runtime/gchelper_native.c \
	shared/runtime/interrupt_char.c \
	shared/runtime/mpirq.c \
	shared/runtime/pyexec.c \
	shared/runtime/softtimer.c \
	shared/runtime/stdout_helpers.c \
	shared/runtime/sys_stdio_mphal.c \

DRIVERS_SRC_C += \
	drivers/bus/softspi.c \

LIBM_SRC_C += $(SRC_LIB_LIBM_C)
LIBM_SRC_C += $(SRC_LIB_LIBM_SQRT_SW_C)

SRC_QSTR += $(SRC_C) $(SHARED_SRC_C)

OBJ += $(PY_O)
OBJ += $(BUILD)/startup.o
OBJ += $(BUILD)/shared/runtime/gchelper_rv32i.o
OBJ += $(addprefix $(BUILD)/, $(SRC_C:.c=.o))
OBJ += $(addprefix $(BUILD)/, $(SHARED_SRC_C:.c=.o))
OBJ += $(addprefix $(BUILD)/, $(DRIVERS_SRC_C:.c=.o))
OBJ += $(addprefix $(BUILD)/, $(LIBM_SRC_C:.c=.o))

all: $(BUILD)/firmware.bin $(BUILD)/firmware.hex

$(BUILD)/startup.o: startup.S
	$(ECHO) "AS $<"
	$(Q)$(CC) $(ARCH_FLAGS) -c -o $@ $<

$(BUILD)/firmware.elf: $(OBJ) ch32v20x.ld $(BOARD_DIR)/memory.ld
	$(ECHO) "LINK $@"
	$(Q)$(CC) $(LDFLAGS) -o $@ $(OBJ) $(LIBS)
	$(Q)$(SIZE) $@

$(BUILD)/firmware.bin: $(BUILD)/firmware.elf
	$(ECHO) "GEN $@"
	$(Q)$(OBJCOPY) -O binary $< $@

$(BUILD)/firmware.hex: $(BUILD)/firmware.elf
	$(Q)$(OBJCOPY) -O ihex $< $@

.PHONY: deploy monitor

# WCH-Link in RV mode.  The filesystem is not touched.
deploy: $(BUILD)/firmware.bin
	$(WLINK) flash --address 0x08000000 $<

monitor:
	picocom -b 115200 $(PORT)

include $(TOP)/py/mkrules.mk
