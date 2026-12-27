# Example 02: `02_uart` — Modular Non-Blocking MMUART0 Command Console

## Overview
Demonstrates a clean separation between firmware initialization (`main.c`) and a non-blocking interactive command parser (`console_cmd.c` / `console_cmd.h`) running over `MMUART0` at `115200 8-N-1` with backspace editing and zero `printf`/`scanf` heap overhead.

**Linked Modules:** `sdk::board`, `sdk::mss_drivers`

---

## Compatible FPGA Designs
Works across **all** Creative Board FPGA designs routing `FTDI_UART0_RXD` (`G3`) and `FTDI_UART0_TXD` (`H3`), LEDs, and user switches:
- `DESIGN=basic`
- `DESIGN=ili9488_maxtouch`
- `DESIGN=ili9488_maxtouch_ddr` *(with `make fpga-copy-fw` + `MEM=envm`)*
- `DESIGN=hx8347d_xpt2046`

---

## Build, Flash & Debug Commands

### Fast eSRAM Debug
```bash
# Terminal 1:
make openocd
# Terminal 2:
make gdb-esram APP=02_uart
```

### Flash to 256 KB eNVM
```bash
make flash APP=02_uart FRESH=1
```

### Pure CMake Preset Commands (`cmd.exe`)
```cmd
cmake --preset m2s025-envm
cmake --build build\m2s025-envm --target flash-02_uart
```

---

## Hardware Verification Steps
1. Connect a serial terminal at **`115200 8-N-1`** and reset/run the board.
2. Verify the interactive prompt appears:
   ```text
   [02_uart] Interactive Shell Ready (115200 8N1). Type 'help'.
   >
   ```
3. Test the built-in commands:
   - `help` — Lists available commands.
   - `led0 on` / `led0 off` — Turns Creative Board `LED0` on or off.
   - `led1 on` / `led1 off` — Turns Creative Board `LED1` on or off.
   - `buttons` — Reports live `UP` / `DOWN` states of `SW2` and `SW3` (hold `SW2` while running `buttons` to confirm `SW2: DOWN`).
