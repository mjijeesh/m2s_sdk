# Example 11: `11_ddr2_memtest` — 64 MB External DDR2 (`0xA0000000`) Diagnostics, HPDMA & Benchmark

## Overview
Verifies and benchmarks the M2S025 Creative Board's on-board **64 MB (32M x 16-bit) DDR2 SDRAM** mapped at **`0xA0000000` .. `0xA3FFFFFF`** through the SmartFusion2 MSS DDR (`MDDR`) controller and High-Performance DMA (`MSS_HPDMA`) engine:

1. **MDDR Controller & PHY Pre-Check (`DDRC_SR`, `MODE_CR`, `MASTER_DLL_SR`):** Safely inspects `MDDR->core.ddrc.DDRC_SR` before touching `0xA0000000` so the Cortex-M3 does not lock up on a bus fault if an non-DDR FPGA bitstream is loaded.
2. **Data Bus Walking-1s / Walking-0s:** Tests all 16 `MDDR_DQ[15:0]` pins across consecutive rising/falling DDR2 beats (32-bit word pairs with capacitive bus-inversion discharge).
3. **Address Bus Aliasing & Density Detection:** Walks every power-of-two byte offset from `4 B` up to `32 MB` (`0xA0000004` .. `0xA2000000`) to detect stuck-high, stuck-low, or shorted row/column/bank pins (`MDDR_ADDR[15:0]`, `MDDR_BA[2:0]`) and confirms the full **64 MB** non-aliasing window.
4. **Byte & Halfword Data-Mask Test (`LDM` / `UDM`):** Executes 8-bit (`STRB`) and 16-bit (`STRH`) writes and verifies neighboring byte lanes on `MDDR_DM_RDQS[1:0]` remain undisturbed.
5. **3-Pass LFSR + Bitwise-Inverse March:** Writes an address-seeded Xorshift32 PRNG pattern ascending, verifies and overwrites with the bitwise complement (`~pattern`) ascending, then verifies descending (1 MB at boot in < 100 ms; full 64 MB on demand via `full` command or **`SW2`** button).
6. **Hardware `MSS_HPDMA` Verification:** Transfers a 4 KB buffer from `eSRAM` -> `DDR2` (`HPDMA_TO_DDR`) and `DDR2` -> `eSRAM` (`HPDMA_FROM_DDR`) using the dedicated MSS High-Performance DMA bridge and verifies bit-exact match.
7. **Throughput Benchmark (`MB/s`):** Measures sequential 32-bit CPU Read/Write vs. `MSS_HPDMA` Read/Write bandwidth across 4 MB of DDR2.

**Linked Modules:** `sdk::board`, `sdk::mss_drivers` (`mss_hpdma`), `dev::bus`

---

## Required FPGA Design & `drivers_config` Sync

Requires **`DESIGN=ili9488_maxtouch_ddr`** (or any custom design with `MDDR` enabled) and its exported `drivers_config` synced to `boards/m2s025_creative/drivers_config/`:

```bash
# 1. Program the DDR2-enabled FPGA design (if not already programmed):
make fpga-program DESIGN=ili9488_maxtouch_ddr

# 2. Sync Libero's exported drivers_config (sets MSS_SYS_MDDR_CONFIG_BY_CORTEX=1 & sys_config_mddr_define.h):
make fpga-copy-fw DESIGN=ili9488_maxtouch_ddr
```

---

## Build, Flash & Debug Commands

> **Important (`eNVM` Boot Requirement):** On SmartFusion2, `SystemInit()` configures the MDDR controller *before* `.data` is copied to RAM, so `g_m2s_mddr_subsys_config` (`sys_config.c`) must reside in **eNVM** (`MEM=envm` / `make flash`).

```bash
# Build & Flash to 256 KB eNVM:
make flash APP=11_ddr2_memtest FRESH=1

# Graphical Debug in VS Code:
#   Select Preset : "M2S025 Creative Board - Flash to 256 KB eNVM"
#   Select Target : "11_ddr2_memtest"
#   Press F5      : "SF2: Flash & Debug in 256KB eNVM (All Apps / LVGL)"
```

---

## Expected UART Output & Interactive `ddr>` Shell (`115200 8-N-1`)

```text
============================================================
  [11_ddr2_memtest] SmartFusion2 64 MB DDR2 Test & Benchmark
  Target Window : 0xA0000000 .. 0xA3FFFFFF (16-bit MDDR)
============================================================
  MDDR Config Macro : MSS_SYS_MDDR_CONFIG_BY_CORTEX=1
  Controller Status : DDRC_SR=0x0001 (op_mode=1 NORMAL) | MODE_CR=0x0080 | PHY_DLL_SR=0x...
  Cache / Remap     : CC_CR=0x00000001 | DDR_CR=0x00000000
[1/6] Data Bus Walking 1s/0s (DQ[15:0] x 2 beats)... PASS
[2/6] Address Bus Aliasing (A0..A25, BA0..BA2)..... PASS (64 MB non-aliasing)
[3/6] Byte/Halfword Write Mask (LDM / UDM lanes)... PASS
[4/6] LFSR + Inverse March (1 MB @ 0xA0000000)..... PASS (... ms)
[5/6] MSS HPDMA Burst (4 KB eSRAM <-> DDR2 DMA).... PASS
[6/6] Bandwidth Benchmark (4 MB @ 0xA0000000):
      CPU 32-bit Write : ... MB/s (... ms)
      CPU 32-bit Read  : ... MB/s (... ms)
      MSS HPDMA Write  : ... MB/s (... ms)
      MSS HPDMA Read   : ... MB/s (... ms)

>>> [RESULT] BOOT DDR2 SELF-TEST PASSED! (LED0 = ON)
    Type 'full' (or press SW2) to test all 64 MB, or 'help' for commands.
ddr>
```

### Interactive Commands
- **`full`** *(or press physical **`SW2`**)* — Runs the 3-pass LFSR + bitwise-inverse March across all **64 MB** (`0xA0000000` .. `0xA3FFFFFF`).
- **`full 16`** — Runs the 3-pass March across the first `16 MB`.
- **`bench 16`** — Benchmarks CPU vs. `MSS_HPDMA` read/write throughput across `16 MB`.
- **`dma A2000000`** — Tests 4 KB `eSRAM <-> DDR2` `MSS_HPDMA` transfer at `0xA2000000`.
- **`write A0000000 CAFEBABE`** / **`read A0000000 64`** — Poke and hex-dump arbitrary DDR2 addresses.
- **`status`** — Prints live `MDDR` controller, PHY DLL lock, and System Builder Cache registers.
