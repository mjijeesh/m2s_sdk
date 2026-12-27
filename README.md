# SmartFusion2 Modular Bare-Metal & LVGL v9 SDK

A clean, controller-modular CMake SDK for the **Microchip SmartFusion2 M2S025 Creative Board** (`PA4M2500_N / VF256`), built directly on CMSIS and MSS peripheral drivers with plug-and-play device discovery (`dev::<ctrl>`), integrated Libero SoC FPGA flows, **LVGL v9** (`v9.6.x`) GUI middleware tracked via Git submodule, and VS Code **Cortex-Debug** graphical debugging powered by **xPack GNU Arm Embedded GCC**.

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
# (or simply run: make lvgl-fetch)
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

## 2. Toolchain & Prerequisites Setup (xPack GCC + Microchip OpenOCD)

This SDK uses **xPack GNU Arm Embedded GCC** (`v15.2.1-1.1` or `v14.2.1-1.1`) as the primary compiler and GDB debugger (providing modern GCC optimization and GDB 14+/15+ required by VS Code `Cortex-Debug`), paired with **Microchip OpenOCD** from SoftConsole for FlashPro5 JTAG and SmartFusion2 `eNVM` flash programming.

| Tool | Role | Recommended Version / Path |
| :--- | :--- | :--- |
| **xPack GNU Arm Embedded GCC** | Primary C/ASM compiler (`arm-none-eabi-gcc`) & GDB (`arm-none-eabi-gdb` >= 14) | `v15.2.1-1.1` extracted under `C:/xpack/xpack-arm-none-eabi-gcc-15.2.1-1.1` |
| **Microchip OpenOCD** | FlashPro5 JTAG server & SmartFusion2 `eNVM` flash driver (`microsemi-cortex-m3.cfg`) | Bundled with **SoftConsole v2021.1+** (`C:/Microchip/SoftConsole-v2021.1/openocd/bin/openocd.exe`) |
| **CMake + Ninja + Make** | Build configuration, fast parallel builds & top-level CLI shortcuts | **CMake 3.21+**, **Ninja**, and GNU **Make** (Git Bash / MSYS2 / GnuWin32) |
| **Libero SoC *(Optional)*** | Rebuilding or programming FPGA bitstreams (`make fpga-*`) | **Libero SoC 2025.2** (`libero.exe` on `PATH` or `LIBERO=<path>`) |

> **Why keep Microchip OpenOCD?** Standard upstream/xPack OpenOCD does not include Microchip's proprietary FlashPro5 JTAG transport or SmartFusion2 `eNVM` flash bank driver, so `openocd.exe` should come from SoftConsole while `gcc` and `gdb` come from xPack.

### Installing xPack GNU Arm Embedded GCC (`C:\xpack`)

Download `xpack-arm-none-eabi-gcc-15.2.1-1.1-win32-x64.zip` from the [xPack GitHub Releases page](https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases), **or** run these commands in **PowerShell** to download and extract it straight into `C:\xpack`:

```powershell
# 1. Create C:\xpack directory
New-Item -ItemType Directory -Force -Path "C:\xpack" | Out-Null

# 2. Download xPack GNU Arm Embedded GCC v15.2.1-1.1
curl.exe -L -o "C:\xpack\xpack-arm-gcc.zip" `
  "https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases/download/v15.2.1-1.1/xpack-arm-none-eabi-gcc-15.2.1-1.1-win32-x64.zip"

# 3. Extract into C:\xpack\xpack-arm-none-eabi-gcc-15.2.1-1.1
tar.exe -xf "C:\xpack\xpack-arm-gcc.zip" -C "C:\xpack"
Remove-Item "C:\xpack\xpack-arm-gcc.zip"

# 4. Verify GCC and GDB versions
& "C:\xpack\xpack-arm-none-eabi-gcc-15.2.1-1.1\bin\arm-none-eabi-gcc.exe" --version
& "C:\xpack\xpack-arm-none-eabi-gcc-15.2.1-1.1\bin\arm-none-eabi-gdb.exe" --version
```

`cmake/arm-none-eabi.cmake` automatically discovers the newest `C:/xpack/xpack-arm-none-eabi-gcc-*/bin` folder on configure (you can also override it anytime via the `TOOLCHAIN_BIN` environment variable, and it falls back to `PATH` or SoftConsole GCC if `C:/xpack` is not present).

---

## 3. Architecture Overview

```text
m2s_sdk/
├── CMakeLists.txt                   # Root CMake build orchestrator (-std=gnu11 for GCC 15+)
├── CMakePresets.json                # m2s025-esram (64 KB RAM) & m2s025-envm (256 KB Flash)
├── Makefile                         # One-line build, flash, FPGA & OpenOCD/GDB shortcuts
├── .gitmodules                      # Tracks middleware/lvgl Git submodule
├── .vscode/                         # Ready-to-use VS Code CMake + Cortex-Debug configurations
│   ├── extensions.json              #   Recommends CMake Tools & Cortex-Debug
│   ├── launch.json                  #   eSRAM, eNVM Flash & Attach graphical debug profiles
│   └── settings.json                #   Points Cortex-Debug to xPack GCC/GDB & Microchip OpenOCD
├── cmake/                           # xPack-first toolchain & sdk_add_device / sdk_add_example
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

## 5. Command-Line Build, Flash & GDB Reference

```bash
# List all discovered examples (01 .. 10)
make list

# Build & Flash any example to 256 KB non-volatile eNVM (uses xPack GCC automatically)
make flash APP=03_spi_flash FRESH=1
make flash APP=09_lvgl_dashboard DISPLAY=ili9488 FRESH=1
make flash APP=10_lvgl_speedometer DISPLAY=hx8347d FRESH=1

# Two-terminal CLI OpenOCD + xPack GDB Debugging:
#   Terminal 1:
make openocd
#   Terminal 2 (64 KB eSRAM fast debug for bare-metal Examples 01..08):
make gdb-esram APP=03_spi_flash
#   Terminal 2 (256 KB eNVM hardware-breakpoint debug for any Example 01..10):
make gdb-envm APP=10_lvgl_speedometer DISPLAY=ili9488
```

---

## 6. Graphical Debugging in VS Code (`CMake Tools` + `Cortex-Debug`)

The repository includes pre-configured `.vscode/extensions.json`, `.vscode/settings.json`, and `.vscode/launch.json` files for one-key (`F5`) graphical debugging—providing source-level breakpoints, variable watch windows, call stacks, CPU core registers, disassembly, and live memory inspection.

### Step 1: Install Recommended VS Code Extensions
Open the `m2s_sdk` folder in VS Code and accept the workspace extension prompt (or install manually from `Ctrl+Shift+X`):
1. **CMake Tools** (`ms-vscode.cmake-tools`)
2. **Cortex-Debug** (`marus25.cortex-debug`)
3. **C/C++** (`ms-vscode.cpptools`)

### Step 2: Verify Paths in `.vscode/settings.json`
By default, `.vscode/settings.json` points to xPack GCC `v15.2.1-1.1` and SoftConsole v2021.1 OpenOCD:
```json
{
  "cmake.useCMakePresets": "always",
  "cortex-debug.armToolchainPath": "C:/xpack/xpack-arm-none-eabi-gcc-15.2.1-1.1/bin",
  "cortex-debug.openocdPath": "C:/Microchip/SoftConsole-v2021.1/openocd/bin/openocd.exe"
}
```
*(If you installed a different xPack release or SoftConsole directory, update the version folder in `.vscode/settings.json`. Note: SoftConsole v2021.1's bundled GDB 8.3 is too old for Cortex-Debug v1.12+, which requires GDB >= 9—pointing `armToolchainPath` to xPack solves this cleanly.)*

### Step 3: Select Preset, Target & Press `F5`
1. **Close any external `make openocd` terminal** so Cortex-Debug can manage OpenOCD automatically without port conflicts.
2. **Select Configure Preset** (bottom status bar or `Ctrl+Shift+P` -> **`CMake: Select Configure Preset`**):
   - **`M2S025 Creative Board - Run from 64 KB eSRAM`** — Fast RAM loading for bare-metal examples `01`..`08`.
   - **`M2S025 Creative Board - Flash to 256 KB eNVM`** — Non-volatile flash build for any example `01`..`10` (required for `09_lvgl_dashboard` and `10_lvgl_speedometer`).
3. **Select Launch/Debug Target** (bottom status bar or `Ctrl+Shift+P` -> **`CMake: Set Launch/Debug Target`**):
   - Pick the example you want to debug (e.g., `03_spi_flash` or `10_lvgl_speedometer`).
   - *Tip:* To switch `DISPLAY_CTRL` between `ili9488` and `hx8347d` inside VS Code, run **`CMake: Edit CMake Cache (UI)`**, change `DISPLAY_CTRL`, and click **Save**.
4. **Launch Debugger (`Ctrl+Shift+D` -> `F5`):**
   - **`SF2: Debug in 64KB eSRAM (Build + Load RAM)`** — Use when the `m2s025-esram` preset is active; loads into `0x20000000`, sets `VTOR`/`$sp`/`$pc`, and halts at `main()`.
   - **`SF2: Flash & Debug in 256KB eNVM (All Apps / LVGL)`** — Use when the `m2s025-envm` preset is active; flashes `0x60000000`, enables Cortex-M3 hardware breakpoints (up to 6 simultaneous flash breakpoints), and halts at `main()`.
   - **`SF2: Attach to Running / Already-Flashed eNVM`** — Attaches and halts at `main()` in ~1 second without re-erasing `eNVM` when the binary on the board is already up to date.
