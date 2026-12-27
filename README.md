# SmartFusion2 Modular Bare-Metal & LVGL v9 SDK

A clean, controller-modular CMake SDK for the **Microchip SmartFusion2 M2S025 Creative Board** (`PA4M2500_N / VF256`), built directly on CMSIS and MSS peripheral drivers with plug-and-play device discovery (`dev::<ctrl>`), integrated Libero SoC FPGA flows, and **LVGL v9** (`v9.6.x`) GUI middleware tracked via Git submodule.

---

## 1. Getting the Repository (Clone or ZIP Download)

Because **`middleware/lvgl`** is configured as a **Git submodule**, how you retrieve the LVGL v9 sources depends on whether you clone with Git or download a GitHub `.zip` archive:

### Option A: Clone via Git (Recommended — Fetches Submodules Automatically)
Use `--recurse-submodules` so Git checks out both `m2s_sdk` and `middleware/lvgl` in one step:

```bash
# Via SSH:
git clone --recurse-submodules git@github.com:mjijeesh/m2s_sdk.git
cd m2s_sdk

# Or via HTTPS:
git clone --recurse-submodules https://github.com/mjijeesh/m2s_sdk.git
cd m2s_sdk
```

**Already cloned without `--recurse-submodules`?**  
If `middleware/lvgl` is empty after a standard `git clone`, initialize and pull the submodule with:
```bash
git submodule update --init --recursive
```

### Option B: Download as a `.zip` Archive from GitHub
GitHub's **"Download ZIP"** button does **not** bundle external Git submodule contents, so `middleware/lvgl/` will be an empty folder after extracting the archive.
- **Bare-metal examples (`01_gpio` .. `08_ymodem_flash`)** have zero external dependencies and build immediately out of the box.
- **To enable LVGL v9 examples (`09_lvgl_dashboard` & `10_lvgl_speedometer`)** after extracting a ZIP download, populate `middleware/lvgl` using one of these methods:
  1. Run the built-in Makefile helper (requires `git` on `PATH`):
     ```bash
     make lvgl-fetch
     ```
  2. Or download the [LVGL `v9.6.1` release archive](https://github.com/lvgl/lvgl/releases/tag/v9.6.1) from GitHub and extract its contents directly into `middleware/lvgl/` (so `middleware/lvgl/src/lv_init.c` exists).

---

## 2. Architecture Overview

```text
m2s_sdk/
├── CMakeLists.txt                   # Root CMake build orchestrator
├── CMakePresets.json                # m2s025-esram (64 KB RAM) & m2s025-envm (256 KB Flash)
├── Makefile                         # One-line build, flash, FPGA & OpenOCD/GDB shortcuts
├── .gitmodules                      # Tracks middleware/lvgl Git submodule
├── cmake/                           # Toolchain & sdk_add_device() / sdk_add_example() macros
├── drivers/                         # Layer 1: Microchip CMSIS, Cortex-M3 HAL & MSS silicon drivers
├── boards/                          # Layer 2: Board pin maps, sys_config clocks, .ld & Libero FPGA
│   └── m2s025_creative/
│       └── fpga/                    #   Modular Libero SoC designs: basic, ili9488_maxtouch, hx8347d_xpt2046
├── devices/                         # Layer 3: Auto-discovered controller drivers (dev::<ctrl>)
│   ├── bus/                         #   dev::bus      - SPI FIFO burst, CoreI2C0 master, Timer2 delay
│   ├── gfx/                         #   dev::gfx      - Bare-metal 2D primitives, buttons & 8x16 font
│   ├── keypad/                      #   dev::keypad   - 1 ms debounced SW2/SW3 short & long press
│   ├── sst26/                       #   dev::sst26    - SST26VF064B 8 MB SPI0 NOR flash controller
│   ├── ymodem/                      #   dev::ymodem   - YMODEM / YMODEM-1K CRC-16 file receiver
│   ├── ili9488/                     #   dev::ili9488  - ILI9488 320x480 SPI1 TFT display controller
│   ├── maxtouch/                    #   dev::maxtouch - maXTouch T100 I2C0 capacitive touch controller
│   ├── hx8347d/                     #   dev::hx8347d  - HX8347D 240x320 SPI1 TFT display controller
│   └── xpt2046/                     #   dev::xpt2046  - XPT2046 SPI1 resistive touch controller
├── middleware/                      # Layer 4: Optional LVGL v9 port bridge (sdk_target_use_lvgl)
│   ├── CMakeLists.txt
│   ├── lvgl_port/                   #   Bridges LVGL v9 to dev::ili9488/hx8347d, touch & keypad
│   └── lvgl/                        #   LVGL v9 Git submodule (--recurse-submodules or make lvgl-fetch)
└── examples/                        # Layer 5: Ordered Reference Applications (01 .. 10)
    ├── 01_gpio/
    ├── 02_uart/
    ├── 03_spi_flash/
    ├── 04_timer/
    ├── 05_ili9488_maxtouch/
    ├── 06_hx8347d_xpt2046/
    ├── 07_display_keypad/
    ├── 08_ymodem_flash/
    ├── 09_lvgl_dashboard/
    └── 10_lvgl_speedometer/
```

---

## 3. Prerequisites

- **Cortex-M3 Toolchain & OpenOCD:** Microchip **SoftConsole v2021.1** (or v2022.2+) providing `arm-none-eabi-gcc` and Microchip `openocd` (`board/microsemi-cortex-m3.cfg`).
- **Build System:** **CMake 3.21+**, **Ninja**, and GNU **Make** (via Git Bash, MSYS2, or GnuWin32).
- **FPGA Flow *(Optional — only needed when rebuilding bitstreams)*:** Microchip **Libero SoC 2025.2** (`libero.exe` on `PATH` or passed via `LIBERO=<path>`).

---

## 4. FPGA Designs & Example Compatibility Matrix

On the M2S025 Creative Board, **LEDs (`GPIO0..1`)**, **User Buttons `SW2`/`SW3` (`GPIO8..9`)**, **FTDI `MMUART0` (`H3`/`G3`)**, and **On-Board SST26 SPI0 Flash (`J14`/`J13`/`K12`/`J12`/`G16`)** share the same pins across all three standard FPGA designs. Only **`MSS_SPI1`**, **`MSS_I2C0`**, and **`GPIO2..7`** change routing depending on whether your display plugs into the **MikroBUS** socket or the **Arduino** shield header:

| Libero FPGA Design (`DESIGN=...`) | Routed Interfaces | Compatible Examples |
| :--- | :--- | :--- |
| **`basic`** | Clocks (100 MHz), LEDs, `SW2`/`SW3`, `MMUART0`, `SPI0` Flash | `01_gpio`, `02_uart`, `03_spi_flash`, `04_timer`, `08_ymodem_flash` |
| **`ili9488_maxtouch`** | Everything in `basic` **+** MikroBUS `SPI1` (`ILI9488`), `I2C0` (`maXTouch`), `GPIO5..7` | `01`..`04`, `05_ili9488_maxtouch`, `07_display_keypad` (`DISPLAY=ili9488`), `08`, `09_lvgl_dashboard` (`DISPLAY=ili9488`), `10_lvgl_speedometer` (`DISPLAY=ili9488`) |
| **`hx8347d_xpt2046`** | Everything in `basic` **+** Arduino `SPI1` (`HX8347D` + `XPT2046`), `GPIO2..7` | `01`..`04`, `06_hx8347d_xpt2046`, `07_display_keypad` (`DISPLAY=hx8347d`), `08`, `09_lvgl_dashboard` (`DISPLAY=hx8347d`), `10_lvgl_speedometer` (`DISPLAY=hx8347d`) |

Build and program any FPGA bitstream directly from the SDK root directory (`boards/m2s025_creative/fpga/`):

```bash
make fpga-list
make fpga-program DESIGN=basic
# or
make fpga-program DESIGN=ili9488_maxtouch
# or
make fpga-program DESIGN=hx8347d_xpt2046
```

---

## 5. Quick Build, Flash & OpenOCD Debug Reference

```bash
# List all discovered examples (01 .. 10)
make list

# Build & Flash any example to 256 KB non-volatile eNVM
make flash APP=03_spi_flash FRESH=1
make flash APP=09_lvgl_dashboard DISPLAY=ili9488 FRESH=1
make flash APP=10_lvgl_speedometer DISPLAY=hx8347d FRESH=1

# Two-terminal OpenOCD + GDB Debugging:
#   Terminal 1:
make openocd
#   Terminal 2 (64 KB eSRAM fast debug for bare-metal Examples 01..08):
make gdb-esram APP=03_spi_flash
#   Terminal 2 (256 KB eNVM hardware-breakpoint debug for any Example 01..10):
make gdb-envm APP=10_lvgl_speedometer DISPLAY=ili9488
```
