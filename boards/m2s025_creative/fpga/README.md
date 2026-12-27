# M2S025 Creative Board — Modular Libero SoC 2025.2 FPGA Designs

This directory contains self-contained, controller-named Libero SoC Tcl scripts and I/O constraints matching the SDK's `dev::` controller modules and example naming:

| `DESIGN` Name | Libero Project | Top SmartDesign | Routed Peripherals | Target Firmware Examples |
| :--- | :--- | :--- | :--- | :--- |
| **`basic`** | `m2s_basic` | `basic_soc` | 100 MHz MSS Clock, `LED0..1`, `SW2..3`, `MMUART0`, `SPI0` (`SST26` Flash) | `01_gpio`, `02_uart`, `03_spi_flash`, `04_timer`, `08_ymodem_flash` |
| **`ili9488_maxtouch`** | `m2s_ili9488_maxtouch` | `ili9488_maxtouch_soc` | Everything in `basic` **+** MikroBUS `SPI1` (`ILI9488`), `I2C0` (`maXTouch`), `GPIO5..7` | `05_ili9488_maxtouch`, `07_display_keypad` (`DISPLAY=ili9488`), `09` & `10` (`DISPLAY=ili9488`) |
| **`hx8347d_xpt2046`** | `m2s_hx8347d_xpt2046` | `hx8347d_xpt2046_soc` | Everything in `basic` **+** Arduino `SPI1` (`HX8347D` + `XPT2046`), `GPIO2..7` | `06_hx8347d_xpt2046`, `07_display_keypad` (`DISPLAY=hx8347d`), `09` & `10` (`DISPLAY=hx8347d`) |

*(Legacy aliases `maxtouch_ac320007` and `waveshare_lcd` are also accepted by `create_design.tcl` and automatically mapped to `ili9488_maxtouch` and `hx8347d_xpt2046`.)*

---

## Build & Program Commands

You can invoke the Libero flow either **from the SDK root** via `make fpga-*` or **directly inside `boards/m2s025_creative/fpga/`**:

### From SDK Root (`m2s_sdk/`)
```bash
# List available FPGA design manifests
make fpga-list

# Create project only (inspect in Libero GUI)
make fpga-create DESIGN=ili9488_maxtouch

# Full synthesis + place-and-route + timing + bitstream generation
make fpga-bitfile DESIGN=ili9488_maxtouch

# Build & program M2S025 FPGA fabric over FlashPro5 JTAG
make fpga-program DESIGN=ili9488_maxtouch
make fpga-program DESIGN=hx8347d_xpt2046
make fpga-program DESIGN=basic

# Clean a single design or entire fpga/build directory
make fpga-clean-project DESIGN=ili9488_maxtouch
make fpga-clean-build
```

### Directly Inside `boards/m2s025_creative/fpga/` (`cmd.exe` or Git Bash)
```cmd
make create  DESIGN=ili9488_maxtouch
make bitfile DESIGN=ili9488_maxtouch
make program DESIGN=ili9488_maxtouch
make program DESIGN=hx8347d_xpt2046 CLEAN=1
```
*(If `libero.exe` is not on your system `PATH`, pass `LIBERO="C:/Microchip/Libero_SoC_2025.2/Libero_SoC/Designer/bin/libero.exe"`.)*
