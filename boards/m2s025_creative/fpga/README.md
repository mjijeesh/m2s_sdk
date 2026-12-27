# M2S025 Creative Board — Modular Libero SoC 2025.2 FPGA Designs & Firmware Sync

This directory contains self-contained, controller-named Libero SoC Tcl scripts, I/O constraints, and automated `drivers_config` export/sync scripts matching the SDK's `dev::` controller modules:

| `DESIGN` Name | Libero Project | Top SmartDesign | Routed Peripherals | Target Firmware Examples |
| :--- | :--- | :--- | :--- | :--- |
| **`basic`** | `m2s_basic` | `basic_soc` | 100 MHz MSS Clock, `LED0..1`, `SW2..3`, `MMUART0`, `SPI0` (`SST26` Flash) | `01_gpio`, `02_uart`, `03_spi_flash`, `04_timer`, `08_ymodem_flash` |
| **`ili9488_maxtouch`** | `m2s_ili9488_maxtouch` | `ili9488_maxtouch_soc` | Everything in `basic` **+** MikroBUS `SPI1` (`ILI9488`), `I2C0` (`maXTouch`), `GPIO5..7` | `05_ili9488_maxtouch`, `07`..`10` (`DISPLAY=ili9488`) |
| **`ili9488_maxtouch_ddr`** | `m2s_ili9488_maxtouch_ddr` | `ili9488_maxtouch_ddr_soc` | Everything in `ili9488_maxtouch` **+** 64 MB external DDR2 (`16-bit MDDR_PADS @ 0xA0000000`) | `11_ddr2_memtest` + all `ili9488` apps |
| **`hx8347d_xpt2046`** | `m2s_hx8347d_xpt2046` | `hx8347d_xpt2046_soc` | Everything in `basic` **+** Arduino `SPI1` (`HX8347D` + `XPT2046`), `GPIO2..7` | `06_hx8347d_xpt2046`, `07`..`10` (`DISPLAY=hx8347d`) |

---

## 1. Exporting Firmware & Syncing `drivers_config` Automatically

Whenever an FPGA design changes MSS clocks, Cache Controller settings, or enables **MDDR (`DDR2`)**, Libero generates an updated **`drivers_config/`** directory (`sys_config.c`, `sys_config.h`, `sys_config_mss_clocks.h`, and `sys_config_mddr_define.h`).

Three dedicated `make` targets automate exporting firmware from Libero and syncing `drivers_config/` directly into **`boards/<BOARD>/drivers_config/`** (including automatically normalizing Libero's `#include "../../CMSIS/..."` paths for CMake):

### From SDK Root (`m2s_sdk/`)
```bash
# 1. Export firmware inside Libero only (-> boards/<BOARD>/fpga/build/m2s_<DESIGN>/export/firmware/drivers_config)
make fpga-export-fw DESIGN=ili9488_maxtouch_ddr

# 2. Copy already-exported drivers_config from Libero project -> boards/<BOARD>/drivers_config/
make fpga-copy-fw DESIGN=ili9488_maxtouch_ddr

# 3. Export firmware in Libero AND copy drivers_config -> boards/<BOARD>/drivers_config/ in one command!
make fpga-sync-fw DESIGN=ili9488_maxtouch_ddr
```
*(You can also target a custom board folder via `BOARD=<boardname>`, e.g. `make fpga-sync-fw BOARD=m2s025_creative DESIGN=ili9488_maxtouch_ddr`.)*

### Directly Inside `boards/m2s025_creative/fpga/`
```bash
make export-fw DESIGN=ili9488_maxtouch_ddr
make copy-fw   DESIGN=ili9488_maxtouch_ddr
make sync-fw   DESIGN=ili9488_maxtouch_ddr
```

> **Note:** `make fpga-create`, `make fpga-bitfile`, `make fpga-program`, and `make fpga-all` also run `export_firmware` automatically at the end of their Tcl flow, so you can run **`make fpga-copy-fw DESIGN=<name>`** anytime after building or programming a design to pull its `drivers_config` into `boards/<boardname>/` without re-launching Libero!

---

## 2. Full FPGA Build & Program Commands (From SDK Root)

```bash
# List available FPGA design manifests
make fpga-list

# Create project & export firmware (inspect in Libero GUI)
make fpga-create DESIGN=ili9488_maxtouch_ddr

# Full synthesis + place-and-route + timing + bitstream + export firmware
make fpga-bitfile DESIGN=ili9488_maxtouch_ddr

# Build & program M2S025 FPGA fabric over FlashPro5 JTAG, then copy drivers_config to boards/m2s025_creative/
make fpga-program DESIGN=ili9488_maxtouch_ddr
make fpga-copy-fw DESIGN=ili9488_maxtouch_ddr
```
