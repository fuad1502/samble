# --- Inputs ----------------------------------------------------------

ifeq ($(BUILD_DIR),)
$(error BUILD_DIR is not set. Point it at a litex_sim output directory)
endif

BUILD_DIR := $(abspath $(BUILD_DIR))
APP_BUILD_DIR = $(BUILD_DIR)/rtos_app

include $(BUILD_DIR)/software/include/generated/variables.mak
include $(SOC_DIRECTORY)/software/common.mak

# --- Paths -----------------------------------------------------------

APP_DIR     := $(abspath .)
RTOS_DIR    := $(abspath third_party/FreeRTOS-Kernel)
RTOS_PORT   := $(RTOS_DIR)/portable/GCC/RISC-V
RTOS_MM     := $(RTOS_DIR)/portable/MemMang
NIMBLE_DIR  := $(abspath third_party/mynewt-nimble)

# --- Sources ---------------------------------------------------------

RTOS_OBJS := \
    tasks.o queue.o list.o timers.o event_groups.o stream_buffer.o \
    port.o portASM.o heap_4.o port_litex.o crt0.o

NIMBLE_PORTING_SRCS := \
		$(NIMBLE_DIR)/porting/npl/freertos/src/nimble_port_freertos.c \
		$(NIMBLE_DIR)/porting/npl/freertos/src/npl_os_freertos.c \
		$(NIMBLE_DIR)/porting/nimble/src/endian.c \
		$(NIMBLE_DIR)/porting/nimble/src/mem.c \
		$(NIMBLE_DIR)/porting/nimble/src/nimble_port.c \
		$(NIMBLE_DIR)/porting/nimble/src/os_cputime.c \
		$(NIMBLE_DIR)/porting/nimble/src/os_cputime_pwr2.c \
		$(NIMBLE_DIR)/porting/nimble/src/os_mbuf.c \
		$(NIMBLE_DIR)/porting/nimble/src/os_mempool.c \
		$(NIMBLE_DIR)/porting/nimble/src/os_msys.c

NIMBLE_HOST_SRCS := \
		$(NIMBLE_DIR)/nimble/host/src/ble_att.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_att_clt.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_att_cmd.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_att_svr.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_cs.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_dtm.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_eatt.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_eddystone.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_gap.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_gattc.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_gatts.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_gatts_lcl.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_adv.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_atomic.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_cfg.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_conn.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_flow.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_hci.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_hci_cmd.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_hci_evt.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_hci_util.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_id.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_log.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_mbuf.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_misc.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_mqueue.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_periodic_sync.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_pvcy.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_shutdown.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_startup.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_hs_stop.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_ibeacon.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_iso.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_l2cap.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_l2cap_coc.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_l2cap_sig.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_l2cap_sig_cmd.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_sm.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_sm_alg.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_sm_cmd.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_sm_lgcy.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_sm_sc.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_store.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_store_util.c \
		$(NIMBLE_DIR)/nimble/host/src/ble_uuid.c \
		$(NIMBLE_DIR)/nimble/host/store/config/src/ble_store_config.c \
		$(NIMBLE_DIR)/nimble/host/store/config/src/ble_store_config_conf.c \
		$(NIMBLE_DIR)/nimble/host/util/src/addr.c

NIMBLE_TPT_SRCS := \
		$(NIMBLE_DIR)/nimble/transport/src/monitor.c \
		$(NIMBLE_DIR)/nimble/transport/src/rx_task.c \
		$(NIMBLE_DIR)/nimble/transport/src/transport.c

NIMBLE_CTRL_SRCS := \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_adv.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_conn.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_conn_hci.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_crypto.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_cs.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_cs_drbg.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_ctrl.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_dtm.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_hci.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_hci_ev.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_hci_supp_cmd.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_hci_vs.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_iso.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_iso_big.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_iso_big_sync.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_isoal.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_pdu.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_rand.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_resolv.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_rfmgmt.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_scan.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_scan_aux.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_sched.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_sync.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_trace.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_utils.c \
		$(NIMBLE_DIR)/nimble/controller/src/ble_ll_whitelist.c

NIMBLE_SRCS := \
		 $(NIMBLE_PORTING_SRCS) \
		 $(NIMBLE_HOST_SRCS) \
		 $(NIMBLE_TPT_SRCS) \
		 $(NIMBLE_CTRL_SRCS) \

NIMBLE_DRV_OBJS := ble_hw.o ble_phy.o hal_timer.o

NIMBLE_LITEX_PORTING_OBJS := npl_os_freertos_litex.o

NIMBLE_OBJS := $(patsubst $(NIMBLE_DIR)/%.c,%.o,$(NIMBLE_SRCS))

APP_OBJS := main.o ble_app.o

OBJECTS := $(APP_OBJS) $(RTOS_OBJS) $(NIMBLE_OBJS) $(NIMBLE_DRV_OBJS) $(NIMBLE_LITEX_PORTING_OBJS)
OBJECTS := $(addprefix $(APP_BUILD_DIR)/,$(OBJECTS))

# Source lookup. The app's src/ must come before the LiteX BIOS directory so
# our main.c beats LiteX's BIOS main.c. porting/litex_rtos/src must come before
# the CPU directory so our crt0.S beats LiteX's version.
vpath %.c $(APP_DIR)/src \
          $(APP_DIR)/porting/litex_rtos/src \
          $(APP_DIR)/porting/nimble/src \
					$(APP_DIR)/drivers/samble/src \
          $(RTOS_DIR) $(RTOS_PORT) $(RTOS_MM) \
          $(NIMBLE_DIR) \
          $(BIOS_DIRECTORY) $(BIOS_DIRECTORY)/cmds $(CPU_DIRECTORY)
vpath %.S $(APP_DIR)/porting/litex_rtos/src \
          $(RTOS_PORT) \
          $(BIOS_DIRECTORY) $(CPU_DIRECTORY)

# --- Flags -----------------------------------------------------------

APP_INC := \
    -I$(APP_DIR)/include

RTOS_INC := \
		-I$(APP_DIR)/porting/litex_rtos/include \
    -I$(RTOS_DIR)/include \
    -I$(RTOS_PORT)

NIMBLE_PORTING_INC := \
		-I$(APP_DIR)/porting/nimble/include \
		-I$(NIMBLE_DIR)/porting/nimble/include \
		-I$(NIMBLE_DIR)/porting/npl/freertos/include \
		-I$(NIMBLE_DIR)/nimble/include

NIMBLE_HOST_INC := \
		-I$(NIMBLE_DIR)/nimble/host/include \
		-I$(NIMBLE_DIR)/nimble/host/src \
		-I$(NIMBLE_DIR)/nimble/host/store/config/include \
		-I$(NIMBLE_DIR)/nimble/host/store/config/src \
		-I$(NIMBLE_DIR)/nimble/host/util/include \
		-I$(NIMBLE_DIR)/nimble/host/util/src

NIMBLE_TPT_INC := \
		-I$(NIMBLE_DIR)/nimble/transport/include \
		-I$(NIMBLE_DIR)/nimble/transport/src

NIMBLE_CTRL_INC := \
		-I$(NIMBLE_DIR)/nimble/controller/include \
		-I$(NIMBLE_DIR)/nimble/controller/src

NIMBLE_INC := \
		 $(NIMBLE_PORTING_INC) \
		 $(NIMBLE_HOST_INC) \
		 $(NIMBLE_TPT_INC) \
		 $(NIMBLE_CTRL_INC)

NIMBLE_DRV_INC := -I$(APP_DIR)/drivers/samble/include

NIMBLE_DEFINES := -DNIMBLE_CFG_CONTROLLER=1 -DNIMBLE_NPL_OS_EXTRA_INCLUDE=\"npl_os_extra.h\"

CFLAGS += $(APP_INC) $(RTOS_INC) $(NIMBLE_INC) $(NIMBLE_DRV_INC) $(NIMBLE_DEFINES)

# TODO: Parse from phy_config.toml
CFLAGS += -DCONFIG_SYS_CLOCK_FREQUENCY=100000000

# The assembler must be able to find freertos_risc_v_chip_specific_extensions.h
# (and portContext.h) when building portASM.S. CFLAGS is passed to $(AS)
# via the compile-helper macros in common.mak, but -I works for both.
ASFLAGS += $(RTOS_INC)

# The LiteX CPU flags encode `-march=rv32i2p0_m`, which the gcc driver
# doesn't map to a multilib directory. Override for the libgcc lookup.
TARGET_LIBGCC := $(shell $(TARGET_PREFIX)gcc -march=rv32im -mabi=ilp32 \
                     -print-libgcc-file-name)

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
