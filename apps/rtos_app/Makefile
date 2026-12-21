# --- Inputs ----------------------------------------------------------

# `clean` and `help` can run without a LiteX SoC build directory.
NO_BUILDDIR_TARGETS := clean help

ifeq ($(filter $(NO_BUILDDIR_TARGETS),$(MAKECMDGOALS)),)
ifeq ($(BUILD_DIR),)
$(error BUILD_DIR is not set. Point it at a litex_sim output directory)
endif

BUILD_DIR := $(abspath $(BUILD_DIR))
APP_BUILD_DIR = $(BUILD_DIR)/rtos_app

include $(BUILD_DIR)/software/include/generated/variables.mak
include $(SOC_DIRECTORY)/software/common.mak
endif

# --- Paths -----------------------------------------------------------

FW_DIR      := $(abspath .)
RTOS_DIR    := $(abspath third_party/FreeRTOS-Kernel)
RTOS_PORT   := $(RTOS_DIR)/portable/GCC/RISC-V
RTOS_MM     := $(RTOS_DIR)/portable/MemMang

# --- Sources ---------------------------------------------------------

RTOS_OBJS := \
    tasks.o queue.o list.o timers.o event_groups.o stream_buffer.o \
    port.o portASM.o heap_4.o

FW_OBJS := main.o port_litex.o crt0.o

OBJECTS := $(FW_OBJS) $(RTOS_OBJS)
OBJECTS := $(addprefix $(APP_BUILD_DIR)/,$(OBJECTS))

# Source lookup. FW_DIR must come first so our crt0.S beats LiteX's
# CPU_DIRECTORY version.
vpath %.c $(FW_DIR) $(EXAMPLE_DIR) \
          $(RTOS_DIR) $(RTOS_PORT) $(RTOS_MM) \
          $(BIOS_DIRECTORY) $(BIOS_DIRECTORY)/cmds $(CPU_DIRECTORY)
vpath %.S $(FW_DIR) $(RTOS_PORT) \
          $(BIOS_DIRECTORY) $(CPU_DIRECTORY)

# --- Flags -----------------------------------------------------------

RTOS_INC := \
    -I$(FW_DIR) \
    -I$(RTOS_DIR)/include \
    -I$(RTOS_PORT)

CFLAGS += $(RTOS_INC)

# The assembler must be able to find freertos_risc_v_chip_specific_extensions.h
# (and portContext.h) when building portASM.S. CFLAGS is passed to $(AS)
# via the compile-helper macros in common.mak, but -I works for both.
ASFLAGS += $(RTOS_INC)

# The LiteX CPU flags encode `-march=rv32i2p0_m`, which the gcc driver
# doesn't map to a multilib directory. Override for the libgcc lookup.
ifeq ($(filter $(NO_BUILDDIR_TARGETS),$(MAKECMDGOALS)),)
TARGET_LIBGCC := $(shell $(TARGET_PREFIX)gcc -march=rv32im -mabi=ilp32 \
                     -print-libgcc-file-name)
endif

# FreeRTOS sources trigger a handful of pedantic warnings that aren't
# worth fixing upstream. Silence them locally.
RTOS_WARN_SILENCE := \
    -Wno-unused-parameter -Wno-unused-function \
    -Wno-sign-compare -Wno-cast-function-type

# --- Targets ---------------------------------------------------------

.PHONY: all clean help

all: $(APP_BUILD_DIR)/rtos_app.bin

help:
	@echo "Usage:"
	@echo "  make BUILD_DIR=<litex_sim output dir>"
	@echo "  make clean"

$(APP_BUILD_DIR)/rtos_app.elf: $(OBJECTS) linker.ld
	$(CC) $(LDFLAGS) -T linker.ld -N -o $@ \
	    $(OBJECTS) \
	    $(PACKAGES:%=-L$(BUILD_DIR)/software/%) \
	    -Wl,--start-group \
	    $(LIBS:lib%=-l%) \
	    $(TARGET_LIBGCC) \
	    -Wl,--end-group \
	    -Wl,--gc-sections \
	    -Wl,-Map,$@.map
ifneq ($(OS),Windows_NT)
	chmod -x $@
endif

$(APP_BUILD_DIR)/%.bin: $(APP_BUILD_DIR)/%.elf
	$(OBJCOPY) -O binary $< $@
ifneq ($(OS),Windows_NT)
	chmod -x $@
endif

# Per-object overrides: suppress noisy warnings for upstream FreeRTOS
# sources (we build them verbatim from the submodule).
$(RTOS_OBJS): CFLAGS += $(RTOS_WARN_SILENCE)

$(APP_BUILD_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(compile)

$(APP_BUILD_DIR)/%.o: %.S
	@mkdir -p $(@D)
	$(assemble)

clean:
	$(RM) $(OBJECTS) $(OBJECTS:.o=.d) $(APP_BUILD_DIR)/rtos_app.elf $(APP_BUILD_DIR)/rtos_app.bin $(APP_BUILD_DIR)/rtos_app.elf.map .*~ *~

-include $(OBJECTS:.o=.d)
