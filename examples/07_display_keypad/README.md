# Example 07: `07_display_keypad` — Touch-Free `SW2`/`SW3` Display Navigation

## Overview
A touch-free 2-page bare-metal instrument interface navigated strictly with the Creative Board's **`SW2` (`MSS_GPIO_8`)** and **`SW3` (`MSS_GPIO_9`)** pushbuttons via `dev::keypad` (1 ms integrating debounce + `600 ms` long-hold detector). Neither `dev::maxtouch` nor `dev::xpt2046` is linked.

| Button Gesture | Action |
| :--- | :--- |
| **`SW2` Short Tap** (`< 600 ms`) | Move cyan/white focus ring to **Next** widget |
| **`SW2` Long Hold** (`>= 600 ms`) | Move focus ring to **Previous** widget |
| **`SW3` Short Tap** (`< 600 ms`) | Toggle / Increment / Activate focused widget |
| **`SW3` Long Hold** (`>= 600 ms`) | Switch between **Page 1 (`CONTROLS`)** and **Page 2 (`TELEMETRY`)** |

**Linked Modules:** `dev::keypad`, `dev::gfx`, `dev::bus`, plus **`dev::ili9488`** *(default)* or **`dev::hx8347d`**

---

## Testing Across Different FPGA Designs & Displays

This single example builds for **either** display controller using the `DISPLAY` (`DISPLAY_CTRL`) build variable:

### Case 1: MikroBUS ILI9488 Display (`ili9488_maxtouch` or `ili9488_maxtouch_ddr` FPGA Design)
1. Program FPGA: `make fpga-program DESIGN=ili9488_maxtouch`
2. Build & Flash firmware (`DISPLAY=ili9488`):
   ```bash
   make flash APP=07_display_keypad DISPLAY=ili9488 FRESH=1
   # Or RAM debug:
   make gdb-esram APP=07_display_keypad DISPLAY=ili9488 FRESH=1
   ```

### Case 2: Arduino Header HX8347D Display (`hx8347d_xpt2046` FPGA Design)
1. Program FPGA: `make fpga-program DESIGN=hx8347d_xpt2046`
2. Build & Flash firmware (`DISPLAY=hx8347d`):
   ```bash
   make flash APP=07_display_keypad DISPLAY=hx8347d FRESH=1
   # Or via CMake Presets directly:
   cmake --preset m2s025-envm --fresh -DDISPLAY_CTRL=hx8347d
   cmake --build build/m2s025-envm --target flash-07_display_keypad
   ```

---

## Hardware Verification Steps
1. Verify **Page 1 (`P1: SW2/SW3 CONTROLS`)** opens with the cyan focus border on **`Board LED 0`**.
2. Tap **`SW3`** to toggle `LED 0` `[ON]`/`OFF`; tap **`SW2`** to step focus through `Board LED 1`, `Mode:` (`MANUAL`/`SWEEP`/`PULSE`), `Level (+10%)`, and `Open Telemetry ->`.
3. Hold **`SW3`** for `>= 600 ms` (or activate `Open Telemetry ->`) to jump to **Page 2 (`P2: LIVE TELEMETRY`)** and step `-10%` / `+10%` while watching the live bar and UART `[KEY]` logs.
