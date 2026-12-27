# ==============================================================================
# Libero SoC FPGA Build & Firmware Export Makefile (Windows cmd.exe & Git Bash/WSL)
# Designs: basic | ili9488_maxtouch | ili9488_maxtouch_ddr | hx8347d_xpt2046
# ==============================================================================
LIBERO      ?= libero.exe
DESIGN      ?= ili9488_maxtouch
MODE        ?= CREATE
CLEAN       ?= 0
BUILD_DIR   ?= $(CURDIR)/build
BOARD_DIR   ?= $(CURDIR)/..
LOG_DIR     := $(BUILD_DIR)/logs
TCL_SCRIPT  := $(CURDIR)/scripts/create_design.tcl
SYNC_SCRIPT := $(CURDIR)/scripts/sync_drivers_config.cmake

CLEAN_FLAG      := $(if $(filter 1 true TRUE yes YES,$(CLEAN)),CLEAN,)
SCRIPT_ARGS_VAL := $(strip $(DESIGN) $(MODE) $(CLEAN_FLAG) $(BUILD_DIR))

.PHONY: help list create export-fw copy-fw sync-fw synthesis pnr timing bitfile program all \
        clean-build clean-project libero-run

help:
	@echo "Libero SoC FPGA Build & Firmware Sync Flow (M2S025 Creative Board)"
	@echo "=================================================================="
	@echo "Usage:"
	@echo "  make [DESIGN=<name>] [CLEAN=0|1] [LIBERO=<exe>] <target>"
	@echo ""
	@echo "Designs:"
	@echo "  basic                  Base MSS (100MHz, LEDs, SW2/3, UART0, SST26 SPI0)"
	@echo "  ili9488_maxtouch       Base + MikroBUS ILI9488 (SPI1) & maXTouch (I2C0)"
	@echo "  ili9488_maxtouch_ddr   ili9488_maxtouch + On-Board 64 MB DDR2 (16-bit MDDR)"
	@echo "  hx8347d_xpt2046        Base + Arduino HX8347D (SPI1) & XPT2046 (SPI1)"
	@echo ""
	@echo "Targets:"
	@echo "  list                   List available design manifests"
	@echo "  create                 Create Libero project, wire constraints & export firmware"
	@echo "  export-fw              Run Libero export_firmware -> build/m2s_<DESIGN>/export/firmware"
	@echo "  copy-fw                Copy already-exported drivers_config -> $(BOARD_DIR)/drivers_config"
	@echo "  sync-fw                Run export-fw + copy-fw in one step"
	@echo "  synthesis              Run SYNTHESIZE"
	@echo "  pnr                    Run SYNTHESIZE + PLACEROUTE"
	@echo "  timing                 Run SYNTHESIZE + PLACEROUTE + VERIFYTIMING"
	@echo "  bitfile                Generate FPGA bitstream & export firmware"
	@echo "  program                Synthesize, PNR, program FPGA via FlashPro & export firmware"
	@echo "  all                    Full flow (Timing + Bitfile + Program + Export Firmware)"
	@echo "  clean-project          Remove $(BUILD_DIR)/m2s_$(DESIGN)"
	@echo "  clean-build            Remove entire $(BUILD_DIR) directory"

list:
	@echo "Available FPGA designs:"
	@echo "  - basic"
	@echo "  - ili9488_maxtouch"
	@echo "  - ili9488_maxtouch_ddr"
	@echo "  - hx8347d_xpt2046"

libero-run:
	cmake -E make_directory "$(LOG_DIR)"
	"$(LIBERO)" "SCRIPT:$(TCL_SCRIPT)" "SCRIPT_ARGS:$(SCRIPT_ARGS_VAL)" "LOGFILE:$(LOG_DIR)/$(DESIGN)_$(MODE).log"

create:
	$(MAKE) MODE=CREATE libero-run

export-fw:
	$(MAKE) MODE=EXPORT_FIRMWARE libero-run

copy-fw:
	cmake -DFPGA_BUILD_DIR="$(BUILD_DIR)" -DDESIGN="$(DESIGN)" -DBOARD_DIR="$(BOARD_DIR)" -P "$(SYNC_SCRIPT)"

sync-fw: export-fw copy-fw

synthesis:
	$(MAKE) MODE=SYNTHESIZE libero-run

pnr:
	$(MAKE) MODE=PLACE_AND_ROUTE libero-run

timing:
	$(MAKE) MODE=VERIFY_TIMING libero-run

bitfile:
	$(MAKE) MODE=BITFILE libero-run

program:
	$(MAKE) MODE=PROGRAM libero-run

all:
	$(MAKE) MODE=ALL libero-run

clean-project:
	cmake -E rm -rf "$(BUILD_DIR)/m2s_$(DESIGN)"

clean-build:
	cmake -E rm -rf "$(BUILD_DIR)"
