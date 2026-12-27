# Example 06: `06_hx8347d_xpt2046` — Bare-Metal HX8347D (240x320) + XPT2046 UI (No LVGL)

## Overview
Runs the exact same display-agnostic `panel_demo_ui.c` control panel and sketch canvas from Example 05 on the **2.8" 240x320 `HX8347D` SPI TFT + `XPT2046` resistive touch** Arduino shield—demonstrating how `gfx_display_t` and `gfx_touch_t` decouple application UI code from underlying display/touch controllers.

**Linked Modules:** `dev::hx8347d`, `dev::xpt2046`, `dev::gfx`, `dev::bus`

---

## Required FPGA Design
Requires the **`hx8347d_xpt2046`** FPGA design, which routes `MSS_SPI1` (`P13`/`P10`/`P12`) and shield control GPIOs (`GPIO2`=SD_CS `P6`, `GPIO3`=TP_CS `P8`, `GPIO4`=LCD_CS `N10`, `GPIO5`=LCD_BL `M10`, `GPIO6`=LCD_DC `P9`, `GPIO7`=TP_IRQ `M7`) to the **Arduino** headers:

```cmd
# From the SDK root directory:
make fpga-program DESIGN=hx8347d_xpt2046
```
*(Notice `dev::xpt2046` dynamically drops the shared `MSS_SPI1` clock from 25 MHz down to ~1.56 MHz during 24-bit resistive ADC reads and restores 25 MHz afterward so LCD writes stay fast.)*

---

## Build, Flash & Debug Commands

```bash
# Fast RAM debug in 64 KB eSRAM:
make gdb-esram APP=06_hx8347d_xpt2046

# Flash to 256 KB eNVM:
make flash APP=06_hx8347d_xpt2046 FRESH=1
```

---

## Hardware Verification Steps
1. Seat the 240x320 HX8347D + XPT2046 shield onto the Creative Board's **Arduino** headers.
2. Confirm the screen displays **`HX8347D Display (240x320)`**, live uptime seconds, and the 3 scaled buttons (`LED 0`, `LED 1`, `CLEAR`).
3. Tap **`LED 0`** / **`LED 1`** with a stylus or finger to toggle board LEDs, draw inside the sketch box, and tap **`CLEAR`** to reset the canvas.
