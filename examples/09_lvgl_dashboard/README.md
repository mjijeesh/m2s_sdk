# Example 09: `09_lvgl_dashboard` — Modular LVGL v9 Gauge & Controls Dashboard

## Overview
Demonstrates **LVGL v9** (`v9.6.x`) running on the SmartFusion2 Cortex-M3 through `middleware/lvgl_port`, supporting **simultaneous touchscreen input and `SW2`/`SW3` hardware button focus navigation**:
- **Page 1 (Gauge Overview):** 270-degree interactive `lv_arc` + synchronized `lv_bar`, live `MM:SS` uptime counter, `Sweep: AUTO/MANUAL` toggle button, and `Controls ->` navigation button.
- **Page 2 (Board Controls):** `lv_switch` widgets controlling physical Creative Board `LED0` and `LED1`, a synchronized `lv_slider` (`0..100%`), and `<- Back to Gauge`.
- **Memory Profile:** Uses a 16-line partial draw buffer (`10.2 KB` on ILI9488 / `7.6 KB` on HX8347D) in 64 KB eSRAM and ~195 KB in 256 KB eNVM.

**Linked Modules:** `middleware/lvgl_port`, `<app>_lvgl`, `dev::keypad`, `dev::bus`, plus selected `DISPLAY` (`dev::ili9488` or `dev::hx8347d`) and `TOUCH` (`dev::maxtouch` or `dev::xpt2046`).

---

## Prerequisite: Fetch LVGL v9 Sources Once
From the SDK root directory:
```bash
make lvgl-fetch
```
*(Clones `lvgl/lvgl` `v9.6.1` into `middleware/lvgl` if not already present. Because LVGL v9 requires ~195 KB of code/font space, LVGL examples target the **256 KB `eNVM`** preset.)*

---

## Building & Testing Across Different FPGA Designs

### Configuration A: `ili9488_maxtouch` (or `ili9488_maxtouch_ddr`) FPGA Design (ILI9488 320x480 + maXTouch)
1. Program FPGA: `make fpga-program DESIGN=ili9488_maxtouch`
2. Build & Flash (`TOUCH=auto` automatically pairs `ili9488` with `maxtouch`):
   ```bash
   make flash APP=09_lvgl_dashboard DISPLAY=ili9488 FRESH=1
   ```

### Configuration B: `hx8347d_xpt2046` FPGA Design (HX8347D 240x320 + XPT2046)
1. Program FPGA: `make fpga-program DESIGN=hx8347d_xpt2046`
2. Build & Flash (`TOUCH=auto` automatically pairs `hx8347d` with `xpt2046`):
   ```bash
   make flash APP=09_lvgl_dashboard DISPLAY=hx8347d FRESH=1
   ```

### Configuration C: Touch-Free Mode on Either Display (`TOUCH=none`)
To compile out touch polling completely and operate LVGL strictly via `SW2`/`SW3` focus groups:
```bash
make flash APP=09_lvgl_dashboard DISPLAY=ili9488 TOUCH=none FRESH=1
```

### Debugging in eNVM with OpenOCD + GDB
```bash
# Terminal 1:
make openocd
# Terminal 2 (uses Cortex-M3 hardware breakpoints automatically):
make gdb-envm APP=09_lvgl_dashboard DISPLAY=ili9488
```

---

## Hardware Verification Steps
1. Verify the dark slate LVGL v9 UI boots smoothly with the sweeping arc gauge and incrementing `Up: MM:SS` clock.
2. **Touch Test:** Drag the arc or slider, tap `Controls ->`, and flip the `LED 0` / `LED 1` switches to light the physical LEDs on the Creative Board.
3. **Keypad Test:** Tap `SW2` to move the focus outline between buttons/switches, tap `SW3` to toggle the focused widget, and hold `SW3` (`>= 600 ms`) to flip pages from anywhere.
