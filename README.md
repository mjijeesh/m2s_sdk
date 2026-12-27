# SmartFusion2 Modular Bare-Metal, DDR2 & LVGL v9 SDK

A clean, controller-modular CMake SDK for the **Microchip SmartFusion2 M2S025 Creative Board** (`PA4M2500_N / VF256`), built directly on CMSIS and MSS silicon drivers with auto-discovered device modules (`dev::<ctrl>`), four integrated Libero SoC 2025.2 FPGA designs (including **64 MB DDR2 MDDR** and automated `drivers_config` firmware export/sync), an **eNVM UART/SPI-Flash -> 64 MB DDR2 bootloader**, **LVGL v9** (`v9.6.x`) GUI middleware via Git submodule, and one-key (`F5`) VS Code **Cortex-Debug** graphical debugging with **xPack GNU Arm Embedded GCC**.

---

## 1. Getting the Repository (Clone or ZIP Download)

Because **`middleware/lvgl`** is tracked as a **Git submodule**, how you retrieve the LVGL v9 sources depends on whether you clone with Git or download a GitHub `.zip` archive:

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

**Already cloned without `--recurse-submodules` (or switched branches)?**  
Initialize and populate `middleware/lvgl` anytime with:
```bash
git submodule update --init --recursive
# (Tip: run 'git config submodule.recurse true' once so branch switches update submodules automatically)
```

### Option B: Download as a `.zip` Archive from GitHub
GitHub's **"Download ZIP"** button does **not** bundle external Git submodule contents, so `middleware/lvgl/` will be an empty folder after extracting the archive.
- **Bare-metal, DDR2 & Bootloader examples (`01_gpio` .. `08_ymodem_flash`, `11_ddr2_memtest`, `12_ddr_bootloader`)** have zero external dependencies and build immediately out of the box.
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
| **Libero SoC *(Optional)*** | Rebuilding FPGA bitstreams or exporting `drivers_config` (`make fpga-*`) | **Libero SoC 2025.2** (`libero.exe` on `PATH` or `LIBERO=<path>`) |

> **Why keep Microchip OpenOCD?** Standard upstream/xPack OpenOCD does not include Microchip's proprietary FlashPro5 JTAG transport or SmartFusion2 `eNVM` flash bank driver, so `openocd.exe` comes from SoftConsole while `gcc` and `gdb` come from xPack.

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

## 3. Repository Architecture & Example Suite (`01` .. `12`)

```text
m2s_sdk/
├── CMakeLists.txt                   # Root CMake build orchestrator (-std=gnu11 for GCC 15+)
├── CMakePresets.json                # m2s025-esram (64 KB), m2s025-envm (256 KB) & m2s025-ddr (64 MB DDR2)
├── Makefile                         # One-line build, flash, DDR build, FPGA sync & OpenOCD/GDB shortcuts
├── .gitmodules                      # Tracks middleware/lvgl Git submodule
├── .vscode/                         # Ready-to-use VS Code CMake + Cortex-Debug configurations
│   ├── extensions.json              #   Recommends CMake Tools & Cortex-Debug
│   ├── launch.json                  #   eSRAM, eNVM Flash & Attach graphical debug profiles
│   └── settings.json                #   Points Cortex-Debug to xPack GCC/GDB & Microchip OpenOCD
├── cmake/                           # xPack-first toolchain, execute-in-smartfusion2-ddr.ld & SDK macros
├── drivers/                         # Layer 1: Microchip CMSIS, Cortex-M3 HAL & MSS silicon drivers
├── boards/                          # Layer 2: Board pin maps, sys_config, .ld & Libero FPGA flow
│   └── m2s025_creative/
│       ├── drivers_config/          #   Active Libero-exported clocks & MDDR config (auto-synced)
│       └── fpga/                    #   Modular Libero designs: basic, ili9488_maxtouch[_ddr], hx8347d_xpt2046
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
└── examples/                        # Layer 5: Ordered Reference Applications (01 .. 12)
    ├── 01_gpio/
    ├── 02_uart/
    ├── 03_spi_flash/
    ├── 04_timer/
    ├── 05_ili9488_maxtouch/
    ├── 06_hx8347d_xpt2046/
    ├── 07_display_keypad/
    ├── 08_ymodem_flash/
    ├── 09_lvgl_dashboard/
    ├── 10_lvgl_speedometer/
    ├── 11_ddr2_memtest/
    └── 12_ddr_bootloader/
```

### Ordered Example Summary (Each Folder Includes Its Own `README.md`)

| Target | Linked Modules | Memory Targets (`MEM=`) | Description |
| :--- | :--- | :--- | :--- |
| **[`01_gpio`](examples/01_gpio/README.md)** | `dev::bus` | `esram`, `envm`, `ddr` | `LED0` heartbeat, `SW3` polling & `SW2` falling-edge NVIC interrupt |
| **[`02_uart`](examples/02_uart/README.md)** | `sdk::board` | `esram`, `envm`, `ddr` | Non-blocking `MMUART0` (`115200 8N1`) interactive command shell |
| **[`03_spi_flash`](examples/03_spi_flash/README.md)** | `dev::sst26` | `esram`, `envm`, `ddr` | On-board 8 MB SST26VF064B SPI0 NOR flash self-test & hex inspector |
| **[`04_timer`](examples/04_timer/README.md)** | `sdk::board` | `esram`, `envm`, `ddr` | Dual-timer scheduling: Cortex-M3 `SysTick` (1 ms) + `MSS_TIM1` ISR |
| **[`05_ili9488_maxtouch`](examples/05_ili9488_maxtouch/README.md)** | `dev::ili9488`, `dev::maxtouch` | `esram`, `envm`, `ddr` | Bare-metal 320x480 TFT + maXTouch capacitive UI & sketch pad (No LVGL) |
| **[`06_hx8347d_xpt2046`](examples/06_hx8347d_xpt2046/README.md)** | `dev::hx8347d`, `dev::xpt2046` | `esram`, `envm`, `ddr` | Bare-metal 240x320 TFT + XPT2046 resistive UI & sketch pad (No LVGL) |
| **[`07_display_keypad`](examples/07_display_keypad/README.md)** | `dev::keypad` + `ili9488`/`hx8347d` | `esram`, `envm`, `ddr` | Touch-free 2-page `SW2`/`SW3` short-tap & long-hold display navigation |
| **[`08_ymodem_flash`](examples/08_ymodem_flash/README.md)** | `dev::ymodem`, `dev::sst26` | `esram`, `envm`, `ddr` | YMODEM / YMODEM-1K (`CRC-16`) UART0 file streamer into SST26 SPI0 flash |
| **[`09_lvgl_dashboard`](examples/09_lvgl_dashboard/README.md)** | `lvgl_port`, `keypad`, display/touch | `envm`, `ddr` | LVGL v9 2-page arc gauge, bar, slider & LED switches (Touch + `SW2`/`SW3`) |
| **[`10_lvgl_speedometer`](examples/10_lvgl_speedometer/README.md)** | `lvgl_port`, `keypad`, display/touch | `envm`, `ddr` | LVGL v9 automotive speedometer cluster (`Montserrat 48`, PRND, Cruise) |
| **[`11_ddr2_memtest`](examples/11_ddr2_memtest/README.md)** | `sdk::mss_drivers` (`mss_hpdma`), `dev::bus` | `envm` (256 KB) | 64 MB external DDR2 (`0xA0000000`) bus/march diagnostics, HPDMA & MB/s benchmark |
| **[`12_ddr_bootloader`](examples/12_ddr_bootloader/README.md)** | `dev::ymodem`, `dev::sst26`, `dev::bus` | `envm` (256 KB) | eNVM UART YMODEM & 7 MB SST26 SPI Flash bootloader -> 64 MB DDR2 cached execution |

---

## 4. FPGA Designs, DDR2 & Automated `drivers_config` Firmware Sync

On the M2S025 Creative Board, **LEDs (`GPIO0..1`)**, **User Buttons `SW2`/`SW3` (`GPIO8..9`)**, **FTDI `MMUART0` (`H3`/`G3`)**, and **On-Board SST26 SPI0 Flash (`J14`/`J13`/`K12`/`J12`/`G16`)** share identical pins across all four FPGA designs. **`MSS_SPI1`**, **`MSS_I2C0`**, **`GPIO2..7`**, and the dedicated **`MDDR_PADS`** DDR2 interface are enabled per design:

| Libero FPGA Design (`DESIGN=...`) | Routed Interfaces | Compatible Examples |
| :--- | :--- | :--- |
| **`basic`** | Clocks (100 MHz), LEDs, `SW2`/`SW3`, `MMUART0`, `SPI0` Flash | `01_gpio`, `02_uart`, `03_spi_flash`, `04_timer`, `08_ymodem_flash` |
| **`ili9488_maxtouch`** | Everything in `basic` **+** MikroBUS `SPI1` (`ILI9488`), `I2C0` (`maXTouch`), `GPIO5..7` | `01`..`04`, `05_ili9488_maxtouch`, `07`..`10` (`DISPLAY=ili9488`) |
| **`ili9488_maxtouch_ddr`** | Everything in `ili9488_maxtouch` **+** On-Board **64 MB DDR2** (`16-bit MDDR` @ `0xA0000000`) | **`11_ddr2_memtest`**, **`12_ddr_bootloader`**, all **`MEM=ddr`** builds + `01`..`05`, `07`..`10` |
| **`hx8347d_xpt2046`** | Everything in `basic` **+** Arduino `SPI1` (`HX8347D` + `XPT2046`), `GPIO2..7` | `01`..`04`, `06_hx8347d_xpt2046`, `07`..`10` (`DISPLAY=hx8347d`) |

### Building Bitstreams & Syncing `drivers_config` Automatically

Whenever you switch between a non-DDR design and `ili9488_maxtouch_ddr` (or change MSS clocks in Libero), sync Libero's exported `drivers_config` (`sys_config.c`, `sys_config.h`, `sys_config_mss_clocks.h`, `sys_config_mddr_define.h`) directly into `boards/<BOARD>/drivers_config/` using the built-in Make targets:

```bash
# List all available FPGA designs for the active board:
make fpga-list

# 1. Build & program an FPGA design via FlashPro5 (automatically runs export_firmware in Libero):
make fpga-program DESIGN=ili9488_maxtouch_ddr

# 2. Copy the exported drivers_config folder -> boards/m2s025_creative/drivers_config/
#    (cleans old config files and normalizes '../../CMSIS/' include paths automatically):
make fpga-copy-fw DESIGN=ili9488_maxtouch_ddr

# Or run Libero export_firmware + copy-fw together in one command anytime:
make fpga-sync-fw DESIGN=ili9488_maxtouch_ddr
```
*(See [`boards/m2s025_creative/fpga/README.md`](boards/m2s025_creative/fpga/README.md) for individual `fpga-create`, `fpga-synthesis`, `fpga-pnr`, `fpga-timing`, `fpga-bitfile`, and `fpga-export-fw` commands.)*

---

## 5. UART -> 64 MB DDR2 Bootloader Workflow (`12_ddr_bootloader` + `MEM=ddr`)

SmartFusion2's internal non-volatile `eNVM` is 256 KB. To iterate rapidly on large multi-megabyte LVGL v9 applications (full font sets, images, charts, keyboards, and multi-megabyte heaps) without wearing out `eNVM` or needing JTAG attached:

1. **Flash `12_ddr_bootloader` Once to eNVM** (with `DESIGN=ili9488_maxtouch_ddr` active and `drivers_config` synced):
   ```bash
   make flash APP=12_ddr_bootloader FRESH=1
   ```
2. **Build Any Application for 64 MB DDR2 (`MEM=ddr` / Preset `m2s025-ddr`):**
   `cmake/execute-in-smartfusion2-ddr.ld` gives your application **32 MB of cached code/rodata** (`0x00000000..0x01FFFFFF`), **32 MB of read/write `.data`/`.bss`/heap** (`0xA2000000..0xA3FFFFFF`), and a **16 KB zero-wait-state stack in internal `eSRAM`** (`0x20000000`), packing `.data` initializers cleanly so `objcopy` emits a compact flat `.bin`:
   ```bash
   make build APP=10_lvgl_speedometer MEM=ddr DISPLAY=ili9488 FRESH=1
   ```
   Output image: `build/m2s025-ddr/examples/10_lvgl_speedometer/10_lvgl_speedometer.bin`
3. **Upload via UART YMODEM & Execute from Cached DDR2:**
   - Open your serial terminal (`115200 8-N-1`) — optional: run `baud 921600` at `boot> ` and switch your terminal to `921600` for ~88 KB/s uploads.
   - Type **`rx`** (or press physical **`SW3`** on the Creative Board) and send `<app>.bin` via **YMODEM** (e.g., Tera Term: *File -> Transfer -> YMODEM -> Send...*).
   - The bootloader verifies the CRC-16 and Cortex-M3 vector table, flushes the MSS Cache Controller, remaps DDR2 to `0x00000000` via its physical eNVM (`0x6000xxxx`) trampoline, and boots your DDR2 application immediately.
   - **Persistent Auto-Boot Option:** Use `stage` followed by `save` at `boot> ` to store up to a **7 MB** DDR2 application inside on-board SST26 SPI0 flash (`0x100000`). On reset, `12_ddr_bootloader` auto-loads it into DDR2 after a 3-second countdown (hold **`SW2`** or press any key to cancel into `boot> `).

---

## 6. Command-Line Build, Flash & GDB Reference

```bash
# List all discovered examples (01 .. 12)
make list

# Build & Flash examples to 256 KB non-volatile eNVM (uses xPack GCC automatically)
make flash APP=03_spi_flash FRESH=1
make flash APP=09_lvgl_dashboard DISPLAY=ili9488 FRESH=1
make flash APP=11_ddr2_memtest FRESH=1
make flash APP=12_ddr_bootloader FRESH=1

# Build an application linked for 64 MB DDR2 execution (upload .bin via 12_ddr_bootloader)
make build APP=10_lvgl_speedometer MEM=ddr DISPLAY=ili9488 FRESH=1

# Two-terminal CLI OpenOCD + xPack GDB Debugging:
#   Terminal 1:
make openocd
#   Terminal 2 (64 KB eSRAM fast debug for non-DDR bare-metal Examples 01..08):
make gdb-esram APP=03_spi_flash
#   Terminal 2 (256 KB eNVM hardware-breakpoint debug for Examples 01..12):
make gdb-envm APP=12_ddr_bootloader
```

---

## 7. Graphical Debugging in VS Code (`CMake Tools` + `Cortex-Debug`)

The repository includes pre-configured `.vscode/extensions.json`, `.vscode/settings.json`, and `.vscode/launch.json` files for one-key (`F5`) graphical debugging—providing source-level breakpoints, variable watch windows, call stacks, CPU core registers, disassembly, and live memory inspection (including `0xA0000000` DDR2).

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
   - **`M2S025 Creative Board - Run from 64 KB eSRAM`** (`m2s025-esram`) — Fast RAM loading for non-DDR bare-metal examples `01`..`08`.
   - **`M2S025 Creative Board - Flash to 256 KB eNVM`** (`m2s025-envm`) — Non-volatile flash build for examples `01`..`12` (required for LVGL in flash, `11_ddr2_memtest`, and `12_ddr_bootloader`).
   - **`M2S025 Creative Board - Execute from 64 MB DDR2`** (`m2s025-ddr`) — Builds flat `.bin` images for UART upload via `12_ddr_bootloader`.
3. **Select Launch/Debug Target** (bottom status bar or `Ctrl+Shift+P` -> **`CMake: Set Launch/Debug Target`**):
   - Pick the example you want to debug (e.g., `03_spi_flash`, `10_lvgl_speedometer`, `11_ddr2_memtest`, or `12_ddr_bootloader`).
   - *Tip:* To switch `DISPLAY_CTRL` between `ili9488` and `hx8347d` inside VS Code, run **`CMake: Edit CMake Cache (UI)`**, change `DISPLAY_CTRL`, and click **Save**.
4. **Launch Debugger (`Ctrl+Shift+D` -> `F5`):**
   - **`SF2: Debug in 64KB eSRAM (Build + Load RAM)`** — Use when `m2s025-esram` is active; loads into `0x20000000`, sets `VTOR`/`$sp`/`$pc`, and halts at `main()`.
   - **`SF2: Flash & Debug in 256KB eNVM (All Apps / LVGL)`** — Use when `m2s025-envm` is active; flashes `0x60000000`, enables Cortex-M3 hardware breakpoints (up to 6 simultaneous flash breakpoints), and halts at `main()`.
   - **`SF2: Attach to Running / Already-Flashed eNVM`** — Attaches and halts at `main()` in ~1 second without re-erasing `eNVM`.