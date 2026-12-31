CPU_CLOCK_RATE ?= 50000000

.PHONY: all
all: app bitstream

.PHONY: test
test: test_bench_test configurator_test phy_test

SOC_ARGS ?= --integrated-rom-size=0x20000 --integrated-sram-size=0x20000 --libc-mode=full --cpu-clock-rate=$(CPU_CLOCK_RATE)

.PHONY: run
run: app
	@cd soc && python3 sim_target.py $(SOC_ARGS) --integrated-rom-init=build/sim/app/app.bin

.PHONY: run-rtos
run-rtos: app-rtos
	@cd soc && python3 sim_target.py $(SOC_ARGS) --integrated-rom-init=build/sim/rtos_app/rtos_app.bin

.PHONY: run-hw
run-hw:
	@pkill -9 -x hw_server
	@pkill -9 -x cs_server
	@openocd -f soc/openocd/pynq_z2.cfg -f soc/openocd/bridge_uart.tcl
	@litex_term /dev/ttyUSB1 --speed 115200

.PHONY: load-hw
load-hw:
	@cd soc && python3 pynq_z2_target.py $(PYNQ_ARGS) --load

# Build sim targets
.PHONY: app
app: soc
	@$(MAKE) -C apps/app BUILD_DIR=../../soc/build/sim

.PHONY: app-rtos
app-rtos: soc
	@$(MAKE) -C apps/rtos_app BUILD_DIR=../../soc/build/sim CPU_CLOCK_RATE=$(CPU_CLOCK_RATE)

.PHONY: soc
soc: phy
	@cd soc && python3 sim_target.py $(SOC_ARGS) --no-compile-gateware

# Build hw targets
.PHONY: bitstream
bitstream: app-hw
	@cd soc && python3 pynq_z2_target.py $(SOC_ARGS) --integrated-rom-init=build/tul_pynq_z2/app/app.bin --build

.PHONY: bitstream-rtos
bitstream-rtos: app-hw-rtos
	@cd soc && python3 pynq_z2_target.py $(SOC_ARGS) --integrated-rom-init=build/tul_pynq_z2/rtos_app/rtos_app.bin --build

.PHONY: app-hw
app-hw: soc-hw
	@$(MAKE) -C apps/app BUILD_DIR=../../soc/build/tul_pynq_z2

.PHONY: app-hw-rtos
app-hw-rtos: soc-hw
	@$(MAKE) -C apps/rtos_app BUILD_DIR=../../soc/build/tul_pynq_z2 CPU_CLOCK_RATE=$(CPU_CLOCK_RATE)

.PHONY: soc-hw
soc-hw: phy
	@cd soc && python3 pynq_z2_target.py $(SOC_ARGS) --build --no-compile-gateware

# Build PHY
.PHONY: phy
phy: phy/src/phy_config.veryl
	@echo "INFO: Building Veryl project"
	@cd phy && veryl build

phy/src/phy_config.veryl: phy/phy_config.toml
	@echo "INFO: Configuring Veryl project"
	@cd phy/configurator && cargo run

phy/phy_config.toml:
	@echo "ERROR: Please create phy_config.toml in phy/. See phy_config.sample.toml"
	@exit 1

# Test targets
.PHONY: configurator_test
configurator_test:
	@echo "INFO: Testing phy_configurator project"
	@cd phy/configurator && cargo test

.PHONY: test_bench_test
test_bench_test:
	@echo "INFO: Testing Veryl test_bench project"
	@cd phy/test_bench && cargo test

.PHONY: phy_test
phy_test: phy
	@echo "INFO: Testing Veryl project"
	@cd phy && veryl test

.PHONY: clean
clean:
	-@$(MAKE) -C apps/app BUILD_DIR=../build/sim clean
	-@$(MAKE) -C apps/app BUILD_DIR=../build/tul_pynq_z2 clean
	-@$(MAKE) -C apps/rtos_app BUILD_DIR=../build/sim clean
	-@$(MAKE) -C apps/rtos_app BUILD_DIR=../build/tul_pynq_z2 clean
	-@rm -rf soc/build
	-@rm -f soc/vivado.*
	-@rm -f phy/src/phy_config.veryl phy/src/iq_emulator.veryl
	-@cd phy && veryl clean
	-@cd phy/test_bench && cargo clean
	-@cd phy/configurator && cargo clean
