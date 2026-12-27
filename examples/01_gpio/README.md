# Example 01: `01_gpio` — GPIO Outputs, Button Polling & NVIC Edge Interrupt

## Overview
Demonstrates SmartFusion2 Microcontroller Subsystem (`MSS_GPIO`) digital outputs, active-polarity-aware pushbutton polling, and falling-edge hardware interrupts via the Cortex-M3 NVIC:
- **`LED0` (`MSS_GPIO_0`, Pin `K16`):** Blinks continuously as a heartbeat indicator.
- **`SW3` (`MSS_GPIO_9`, Pin `H13`):** Polled in the main loop; holding `SW3` accelerates the `LED0` blink rate by 4x (`400 ms` -> `100 ms`).
- **`SW2` (`MSS_GPIO_8`, Pin `H12`):** Configured with `MSS_GPIO_IRQ_EDGE_NEGATIVE` (`GPIO8_IRQn`); pressing `SW2` triggers `GPIO8_IRQHandler()` to toggle **`LED1` (`MSS_GPIO_1`, Pin `N16`)** and logs the interrupt event over `MMUART0`.

**Linked Modules:** `sdk::board`, `sdk::mss_drivers`, `dev::bus`

---

## Compatible FPGA Designs
Works identically on **all** Creative Board FPGA designs because LEDs, buttons, and `MMUART0` share the common base pinout:
- `DESIGN=basic`
- `DESIGN=ili9488_maxtouch`
- `DESIGN=ili9488_maxtouch_ddr` *(with `make fpga-copy-fw` + `MEM=envm`)*
- `DESIGN=hx8347d_xpt2046`

```cmd
# From the SDK root directory (only needed if FPGA is unprogrammed):
make fpga-program DESIGN=basic
```

---

## Build, Flash & Debug Commands

### Option A: Fast 64 KB eSRAM Debug (OpenOCD + GDB)
```bash
# Terminal 1: Start OpenOCD server
make openocd

# Terminal 2: Build for eSRAM, load into 0x20000000, and halt at main()
make gdb-esram APP=01_gpio FRESH=1
```

### Option B: Flash to Non-Volatile 256 KB eNVM (`0x60000000`)
```bash
# Via Makefile:
make flash APP=01_gpio FRESH=1

# Or via Windows cmd.exe + CMake Presets:
cmake --preset m2s025-envm --fresh
cmake --build build\m2s025-envm --target flash-01_gpio
```

---

## Hardware Verification Steps
1. Open a serial terminal (Tera Term / PuTTY) on the Creative Board FTDI COM port at **`115200 8-N-1`**.
2. Confirm the boot banner prints:
   ```text
   [01_gpio] SW2 IRQ toggles LED1 | Hold SW3 for fast LED0 blink
   ```
3. Verify **`LED0`** blinks steadily at ~1.25 Hz (`400 ms` half-period).
4. Hold **`SW3`** down and confirm **`LED0`** speeds up to 5 Hz (`100 ms` half-period).
5. Press **`SW2`** and verify **`LED1`** toggles state immediately while the serial console prints:
   ```text
   [IRQ] SW2 edge -> LED1 toggled
   ```
   *(Note: Physical `SW1` on the Creative Board is wired to hardware `DEVRST_N` and resets the chip.)*
