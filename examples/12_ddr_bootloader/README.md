# Example 12: eNVM Bootloader — UART YMODEM & SPI Flash to 64 MB DDR2 (`12_ddr_bootloader`)

A compact (~19 KB) non-volatile `eNVM` bootloader for the **SmartFusion2 M2S025 Creative Board** that initializes the on-board **64 MB DDR2** (`0xA0000000`), receives arbitrarily large (`MEM=ddr`, up to **32 MB code + 32 MB data/heap**) firmware binaries over `MMUART0` via **YMODEM / YMODEM-1K (`CRC-16`)**, optionally stores up to a **7 MB** image in on-board **SST26VF064B SPI0 NOR flash** for standalone power-on auto-boot, and remaps DDR2 to `0x00000000` with MSS instruction caching enabled.

---

## 1. Required Hardware & FPGA Bitstream

- **Board:** M2S025 Creative Board
- **Required FPGA Design:** **`ili9488_maxtouch_ddr`** (or any custom design with `MDDR_PADS` enabled and `drivers_config` synced so `MSS_SYS_MDDR_CONFIG_BY_CORTEX == 1`)
- **Serial Console:** FTDI USB-UART (`MMUART0`) at **`115200 8-N-1`** (runtime switchable up to **`921600` baud** via `baud 921600`)

Program the DDR2 FPGA design, sync its `drivers_config`, and flash the bootloader once into `eNVM`:

```bash
make fpga-program DESIGN=ili9488_maxtouch_ddr
make fpga-copy-fw DESIGN=ili9488_maxtouch_ddr
make flash APP=12_ddr_bootloader FRESH=1
```

---

## 2. Memory Map & Remap Architecture (`MEM=ddr`)

Applications built with **`MEM=ddr`** (CMake preset `m2s025-ddr`, linked via `cmake/execute-in-smartfusion2-ddr.ld`) use the following hardware layout:

| Region | Address Window | Size | Role |
| :--- | :--- | :--- | :--- |
| **`external_ram` (Remapped DDR2)** | `0x00000000` .. `0x01FFFFFF` | **32 MB** | Vector table, `.text`, `.rodata` (fonts/images) — cached via SmartFusion2 MSS Cache Controller (`CC_CR = 1`) |
| **`data_external_ram` (System Bus DDR2)** | `0xA2000000` .. `0xA3FFFFFF` | **32 MB** | Coherent read/write `.data`, `.bss`, and multi-megabyte LVGL heap (`AT>external_ram` keeps `.bin` flat & small) |
| **`esram` (Internal Zero-Wait SRAM)** | `0x20000000` .. `0x2000FFFF` | **64 KB** | Fast 16 KB Cortex-M3 Main Stack (`MSP`) |

### Safe Physical-eNVM Remap Handoff (`0x6000xxxx`)
When jumping to the uploaded DDR2 image:
1. The bootloader drains the DDR bridge write buffer (`SYSREG->DDRB_BUF_EMPTY_SR`), disables interrupts/SysTick, and branches into `envm_remap_ddr_and_jump()` via its **physical unremapped eNVM alias (`0x60000000 | addr`)**.
2. Executing safely from `0x6000xxxx`, it flushes the MSS Cache Controller (`FLUSH_CR`), clears `ESRAM_CR` and `ENVM_REMAP_BASE_CR`, asserts `SYSREG->DDR_CR = 1` (mapping physical DDR2 `0xA0000000` onto `0x00000000`), re-enables the MSS Cache Controller (`CC_CR`), sets `SCB->VTOR = 0x00000000`, loads `MSP`, and branches to the DDR2 application's `Reset_Handler`.
3. Inside the DDR2 application's `SystemInit()` (`system_m2sxxx.c`), `if (0u == SYSREG->DDR_CR)` automatically evaluates false and skips re-resetting the active MDDR controller.

---

## 3. Building & Uploading a DDR2 Application

### Step 1: Compile Any App with `MEM=ddr`
```bash
make build APP=10_lvgl_speedometer MEM=ddr DISPLAY=ili9488 FRESH=1
```
This produces:
`build/m2s025-ddr/examples/10_lvgl_speedometer/10_lvgl_speedometer.bin`

### Step 2: Upload Over YMODEM & Run
1. At the `boot> ` prompt (`115200 8-N-1`), optionally switch to `921600` baud for fast transfers:
   ```text
   boot> baud 921600
   ```
   *(Update your serial terminal baud rate to `921600` and press Enter.)*
2. Start YMODEM receive-and-run by typing **`rx`** or pressing physical **`SW3`** on the Creative Board.
3. In Tera Term, select **File -> Transfer -> YMODEM -> Send...** and pick `10_lvgl_speedometer.bin`.
4. After 100%, the bootloader verifies the DDR2 readback `CRC-16` and Cortex-M3 vector table, then immediately boots the application from DDR2!

---

## 4. `boot> ` Interactive Shell & Auto-Boot Commands

| Command / Button | Action |
| :--- | :--- |
| **`rx`** *(or press **`SW3`**)* | Receive a `MEM=ddr` `.bin` via YMODEM straight into `0xA0000000`, verify CRC-16 + vectors, and **boot immediately** |
| **`stage`** | Receive a `MEM=ddr` `.bin` via YMODEM into `0xA0000000` **without** booting yet (useful before running `save`) |
| **`save`** | Persist the staged DDR2 image into on-board 8 MB SST26 SPI0 flash (`0x00100000`, up to **7 MB** payload). Automatically boots on future power-ups after a 3s countdown! |
| **`go`** | Boot the currently staged image in DDR2 |
| **`fboot`** | Load the saved image from SST26 SPI0 flash into DDR2 (`0xA0000000`), verify CRC-16, and boot |
| **`ferase`** | Erase the auto-boot header in SST26 SPI0 flash (`0x00100000`) |
| **`baud <rate>`** | Switch `MMUART0` speed (`115200`, `230400`, `460800`, or `921600`) |
| **`info`** | Display MDDR readiness, active baud rate, staged DDR2 image info, and SST26 flash slot status |
| **Hold `SW2` on Reset** | Skips the 3-second SST26 SPI0 flash auto-boot countdown and drops straight to `boot> ` |