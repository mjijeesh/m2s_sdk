# Example 05: `05_ili9488_maxtouch` — Bare-Metal ILI9488 (320x480) + maXTouch UI (No LVGL)

## Overview
Drives the **AC320007** 3.5" 320x480 display module (`ILI9488` 4-wire SPI1 + Microchip `maXTouch` T100 capacitive touch over `MSS_I2C0`) using the lightweight `dev::gfx` 2D graphics engine (**zero LVGL overhead**, < 18 KB Flash, fits in 64 KB eSRAM or 256 KB eNVM):
- Renders a header banner, live 1-second uptime readout, and three interactive touch buttons (**`LED 0`**, **`LED 1`**, **`CLEAR`**).
- Provides a real-time finger-painting sketch pad and live `(X, Y)` coordinate status bar at the bottom of the screen.

**Linked Modules:** `dev::ili9488`, `dev::maxtouch`, `dev::gfx`, `dev::bus`

---

## Required FPGA Design
Requires the **`ili9488_maxtouch`** (or **`ili9488_maxtouch_ddr`**) FPGA design, which routes `MSS_SPI1` (`T12`/`R12`/`R13`/`T13`), `MSS_I2C0` (`T7`/`R6` via `BIBUF`), `LCD_RSTn` (`GPIO5` -> `R10`), `LCD_DC` (`GPIO6` -> `R8`), and `TOUCH_INT` (`GPIO7` -> `T8`) to the **MikroBUS** socket:

```cmd
# From the SDK root directory:
make fpga-program DESIGN=ili9488_maxtouch
```
> **Note:** This example will not display on the `hx8347d_xpt2046` or `basic` FPGA bitstreams because `SPI1` and `GPIO5..7` are routed to different package pins. For the Arduino-header HX8347D + XPT2046 panel, use **`06_hx8347d_xpt2046`**.

---

## Build, Flash & Debug Commands

```bash
# Fast RAM debug in 64 KB eSRAM (Terminal 1 running 'make openocd'):
make gdb-esram APP=05_ili9488_maxtouch

# Flash to 256 KB eNVM:
make flash APP=05_ili9488_maxtouch FRESH=1
```

---

## Hardware Verification Steps
1. Seat the AC320007 display adapter into the Creative Board's **MikroBUS** header and power on / reset.
2. Confirm the 320x480 screen clears to dark navy with the **`ILI9488 Display (320x480)`** header and incrementing `Uptime (s)` counter.
3. Tap **`LED 0`** and **`LED 1`** on the touchscreen—verify the physical Creative Board LEDs toggle and the brush color changes.
4. Drag your finger inside the black sketch canvas to draw smooth strokes and watch live `DOWN X: ... Y: ...` coordinates update in the footer. Tap **`CLEAR`** to erase the canvas.
