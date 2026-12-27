# ==============================================================================
# Top-Level Makefile Wrapper for Firmware, LVGL Fetch, OpenOCD/GDB & Libero FPGA
# Primary Compiler/GDB : xPack GNU Arm Embedded GCC (C:/xpack/xpack-arm-none-eabi-gcc-*)
# JTAG / eNVM Server   : Microchip OpenOCD (from SoftConsole v2021.1+)
# ==============================================================================
BOARD       ?= m2s025_creative
OPENOCD_DEV ?= M2S025
APP         ?= 01_gpio
MEM         ?= esram
DISPLAY     ?= ili9488
TOUCH       ?= auto
LVGL_TAG    ?= v9.6.1
PORT        ?= 3333
FRESH       ?= 0

# Libero SoC FPGA variables (designs: basic | ili9488_maxtouch | hx8347d_xpt2046)
DESIGN      ?= ili9488_maxtouch
FPGA_CLEAN  ?= 0
LIBERO      ?= libero.exe
FPGA_DIR     = boards/$(BOARD)/fpga

BUILD_DIR   := build/m2s025-$(MEM)
FRESH_FLAG  := $(if $(filter 1,$(FRESH)),--fresh,)

UNAME_S := $(shell uname -s 2>/dev/null || echo Windows)
ifneq ($(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S))$(findstring Windows,$(UNAME_S)),)
  OPENOCD_BIN ?= C:/Microchip/SoftConsole-v2021.1/openocd/bin/openocd.exe
  XPACK_GDB   := $(lastword $(sort $(wildcard C:/xpack/xpack-arm-none-eabi-gcc-*/bin/arm-none-eabi-gdb.exe)))
  ifneq ($(XPACK_GDB),)
    GDB_BIN   ?= $(XPACK_GDB)
  else
    GDB_BIN   ?= arm-none-eabi-gdb.exe
  endif
else
  OPENOCD_BIN ?= openocd
  GDB_BIN     ?= arm-none-eabi-gdb
endif

.PHONY: help list lvgl-fetch configure build all flash openocd gdb gdb-esram gdb-envm attach-envm clean \
        fpga-help fpga-list fpga-create fpga-synthesis fpga-pnr fpga-timing fpga-bitfile fpga-program \
        fpga-all fpga-clean-project fpga-clean-build

help:
	@echo "Modular SmartFusion2 SDK Shortcuts (xPack ARM GCC + Microchip OpenOCD):"
	@echo ""
	@echo "  Firmware & LVGL Targets:"
	@echo "    make list                                                 - List ordered examples (01..10)"
	@echo "    make lvgl-fetch                                           - Init LVGL submodule (or clone if ZIP download)"
	@echo "    make build APP=05_ili9488_maxtouch                        - Build ILI9488 + maXTouch bare-metal app"
	@echo "    make build APP=06_hx8347d_xpt2046                         - Build HX8347D + XPT2046 bare-metal app"
	@echo "    make build APP=07_display_keypad DISPLAY=hx8347d          - Build button UI for HX8347D (or ili9488)"
	@echo "    make flash APP=08_ymodem_flash                            - Flash YMODEM -> SST26 loader to eNVM"
	@echo "    make flash APP=09_lvgl_dashboard DISPLAY=ili9488          - Flash LVGL v9 Dashboard (or DISPLAY=hx8347d)"
	@echo "    make flash APP=10_lvgl_speedometer DISPLAY=ili9488        - Flash LVGL v9 Speedometer (or DISPLAY=hx8347d)"
	@echo "    make openocd                                              - Start OpenOCD GDB server (Terminal 1)"
	@echo "    make gdb-esram APP=03_spi_flash                           - Build eSRAM, load & debug in RAM"
	@echo "    make gdb-envm APP=10_lvgl_speedometer                     - Build eNVM, load & debug at main()"
	@echo "    make attach-envm APP=10_lvgl_speedometer                  - Debug already-flashed eNVM (fast)"
	@echo "    make clean                                                - Remove firmware build/ folder"
	@echo ""
	@echo "  Libero FPGA Targets (DESIGN = basic | ili9488_maxtouch | hx8347d_xpt2046):"
	@echo "    make fpga-list                                            - List available FPGA designs for $(BOARD)"
	@echo "    make fpga-create DESIGN=ili9488_maxtouch                  - Create Libero project"
	@echo "    make fpga-bitfile DESIGN=ili9488_maxtouch                 - Synthesize, PNR, verify timing & bitfile"
	@echo "    make fpga-program DESIGN=ili9488_maxtouch                 - Build & program FPGA fabric via FlashPro"
	@echo "    make fpga-program DESIGN=hx8347d_xpt2046                  - Build & program HX8347D + XPT2046 design"
	@echo "    make fpga-clean-project DESIGN=ili9488_maxtouch           - Delete single Libero project directory"
	@echo "    make fpga-clean-build                                     - Delete entire $(FPGA_DIR)/build directory"

list:
	@find examples -mindepth 1 -maxdepth 1 -type d -exec basename {} \; | sort

lvgl-fetch:
	@if [ -f "middleware/lvgl/src/lv_init.c" ]; then \
		echo "[LVGL] middleware/lvgl is already present."; \
	elif [ -d ".git" ] && [ -f ".gitmodules" ]; then \
		echo "[LVGL] Initializing middleware/lvgl Git submodule..."; \
		git submodule update --init --recursive middleware/lvgl; \
	else \
		echo "[LVGL] Cloning lvgl/lvgl ($(LVGL_TAG)) into middleware/lvgl..."; \
		rm -rf middleware/lvgl; \
		git clone --depth 1 --branch $(LVGL_TAG) https://github.com/lvgl/lvgl.git middleware/lvgl; \
	fi

configure:
	cmake --preset m2s025-$(MEM) $(FRESH_FLAG) \
		-DSDK_BOARD=$(BOARD) \
		-DDISPLAY_CTRL=$(DISPLAY) \
		-DTOUCH_CTRL=$(TOUCH)

build: configure
	cmake --build $(BUILD_DIR) --target $(APP)

all: configure
	cmake --build $(BUILD_DIR)

flash:
	cmake --preset m2s025-envm $(FRESH_FLAG) \
		-DSDK_BOARD=$(BOARD) \
		-DDISPLAY_CTRL=$(DISPLAY) \
		-DTOUCH_CTRL=$(TOUCH)
	cmake --build build/m2s025-envm --target flash-$(APP)

openocd:
	"$(OPENOCD_BIN)" -c "set DEVICE $(OPENOCD_DEV)" -f board/microsemi-cortex-m3.cfg -c "gdb_port $(PORT)"

gdb: build
	@if [ "$(MEM)" = "envm" ]; then \
		"$(GDB_BIN)" -q "$(BUILD_DIR)/examples/$(APP)/$(APP).elf" -x cmake/debug_envm.gdb; \
	else \
		"$(GDB_BIN)" -q "$(BUILD_DIR)/examples/$(APP)/$(APP).elf" -x cmake/debug_esram.gdb; \
	fi

gdb-esram:
	$(MAKE) MEM=esram APP=$(APP) BOARD=$(BOARD) DISPLAY=$(DISPLAY) TOUCH=$(TOUCH) FRESH=$(FRESH) gdb

gdb-envm:
	$(MAKE) MEM=envm APP=$(APP) BOARD=$(BOARD) DISPLAY=$(DISPLAY) TOUCH=$(TOUCH) FRESH=$(FRESH) gdb

attach-envm:
	$(MAKE) MEM=envm APP=$(APP) BOARD=$(BOARD) DISPLAY=$(DISPLAY) TOUCH=$(TOUCH) FRESH=$(FRESH) build
	"$(GDB_BIN)" -q "build/m2s025-envm/examples/$(APP)/$(APP).elf" -x cmake/attach_envm.gdb

clean:
	cmake -E rm -rf build

# --- Libero SoC FPGA Passthrough Targets ---

fpga-help:
	$(MAKE) -C "$(FPGA_DIR)" help DESIGN=$(DESIGN) CLEAN=$(FPGA_CLEAN) LIBERO="$(LIBERO)"

fpga-list:
	$(MAKE) -C "$(FPGA_DIR)" list

fpga-create:
	$(MAKE) -C "$(FPGA_DIR)" create DESIGN=$(DESIGN) CLEAN=$(FPGA_CLEAN) LIBERO="$(LIBERO)"

fpga-synthesis:
	$(MAKE) -C "$(FPGA_DIR)" synthesis DESIGN=$(DESIGN) CLEAN=$(FPGA_CLEAN) LIBERO="$(LIBERO)"

fpga-pnr:
	$(MAKE) -C "$(FPGA_DIR)" pnr DESIGN=$(DESIGN) CLEAN=$(FPGA_CLEAN) LIBERO="$(LIBERO)"

fpga-timing:
	$(MAKE) -C "$(FPGA_DIR)" timing DESIGN=$(DESIGN) CLEAN=$(FPGA_CLEAN) LIBERO="$(LIBERO)"

fpga-bitfile:
	$(MAKE) -C "$(FPGA_DIR)" bitfile DESIGN=$(DESIGN) CLEAN=$(FPGA_CLEAN) LIBERO="$(LIBERO)"

fpga-program:
	$(MAKE) -C "$(FPGA_DIR)" program DESIGN=$(DESIGN) CLEAN=$(FPGA_CLEAN) LIBERO="$(LIBERO)"

fpga-all:
	$(MAKE) -C "$(FPGA_DIR)" all DESIGN=$(DESIGN) CLEAN=$(FPGA_CLEAN) LIBERO="$(LIBERO)"

fpga-clean-project:
	$(MAKE) -C "$(FPGA_DIR)" clean-project DESIGN=$(DESIGN)

fpga-clean-build:
	$(MAKE) -C "$(FPGA_DIR)" clean-build
