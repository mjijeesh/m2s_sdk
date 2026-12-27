# Example 10: `10_lvgl_speedometer` — Modular LVGL v9 Automotive Speedometer Cluster

## Overview
A 3-layer modular automotive instrument cluster built on **LVGL v9** (`v9.6.x`), separating boot/superloop (`main.c`), pure hardware-independent LVGL widget construction (`ui/speedometer_ui.c`), and vehicle state/hardware I/O (`app/speedometer_ctrl.c`):
- **Visual Design:** Deep charcoal dial (`#15171A`), 270-degree flat-capped maroon guide track + thick crimson active speed arc (`0..270 km/h`, with `135 km/h` at 12 o'clock), full **48 px Montserrat** digital speed readout, live distance-integrating odometer (`9138 km`), and interactive circular **`P  R  N  D`** gear badge.
- **eNVM Footprint Optimization:** Fits the 95 KB `lv_font_montserrat_48` table inside the M2S025's 256 KB eNVM (~215 KB total, ~40 KB free headroom) by using `lv_snprintf`, `LV_USE_THEME_SIMPLE`, and lightweight clickable `lv_obj_t` touch hitboxes.
- **Board LED Telemetry:** `LED0` lights at high speed (`>= 120 km/h`); `LED1` lights whenever Drive (`D`) is engaged.

---

## Prerequisite: Fetch LVGL v9 Sources Once
```bash
make lvgl-fetch
```

---

## Building & Testing Across Different FPGA Designs

`speedometer_ui.c` automatically adapts its dial diameter, arc stroke width, and PRND badge spacing to both **320x480 (`ILI9488`)** and **240x320 (`HX8347D`)** resolutions:

### Configuration A: `ili9488_maxtouch` (or `ili9488_maxtouch_ddr`) FPGA Design (AC320007 320x480 + maXTouch)
1. Program FPGA: `make fpga-program DESIGN=ili9488_maxtouch`
2. Build & Flash:
   ```bash
   make flash APP=10_lvgl_speedometer DISPLAY=ili9488 FRESH=1
   ```
   *(Or via Windows `cmd.exe` + CMake Presets:)*
   ```cmd
   cmake --preset m2s025-envm --fresh -DDISPLAY_CTRL=ili9488 -DTOUCH_CTRL=auto
   cmake --build build\m2s025-envm --target flash-10_lvgl_speedometer
   ```

### Configuration B: `hx8347d_xpt2046` FPGA Design (Waveshare 240x320 + XPT2046)
1. Program FPGA: `make fpga-program DESIGN=hx8347d_xpt2046`
2. Build & Flash:
   ```bash
   make flash APP=10_lvgl_speedometer DISPLAY=hx8347d FRESH=1
   ```

### Debugging in eNVM via OpenOCD
```bash
# Terminal 1:
make openocd
# Terminal 2:
make gdb-envm APP=10_lvgl_speedometer DISPLAY=ili9488
```

---

## Hardware Verification Steps
1. **Boot & Auto-Cruise:** On reset, the cluster holds the `135 km/h` hero frame in gear `D` (`LED0` ON, `LED1` ON) for ~2.5 seconds, then sweeps smoothly between `75` and `195 km/h` while incrementing the odometer in `km`.
2. **Touch Controls:**
   - **Drag the crimson arc** anywhere from `0` to `270 km/h` -> switches automatically to `MANUAL MODE` and tracks your finger smoothly.
   - **Tap `P`, `R`, `N`, or `D`** -> moves the circular gear ring badge (shifting to `P` drops speed to `0 km/h`; `D` lights `LED1`).
   - **Tap the center `135` speed digits** -> toggles `CRUISE DEMO` vs. `MANUAL MODE`.
3. **Physical `SW2` / `SW3` Controls (works with or without touch):**
   - **`SW2` Short Tap:** `+15 km/h` | **`SW2` Long Hold (`>= 600 ms`):** `-15 km/h`
   - **`SW3` Short Tap:** Cycle gear (`P -> R -> N -> D`) | **`SW3` Long Hold:** Toggle Auto-Cruise Demo
4. **UART Telemetry (`115200 8-N-1`):** Logs every gear shift, mode toggle, button press, and initial touch coordinate `[TOUCH] X=... Y=... | Speed=... km/h Gear=...`.
