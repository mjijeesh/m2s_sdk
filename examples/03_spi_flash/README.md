# Example 03: `03_spi_flash` — On-Board SST26VF064B SPI0 NOR Flash Self-Test & Shell

## Overview
Drives the M2S025 Creative Board's dedicated 64-Mbit (8 MB) **Microchip SST26VF064B** SPI NOR flash (`MSS_SPI0`, `SS0`) using the standalone `dev::sst26` controller module:
- Automatically reads the 3-byte JEDEC ID (`0xBF 0x26 0x43`) and issues the SST26 **Global Block-Protection Unlock (`WREN 0x06` + `ULBPR 0x98`)** required before SST26 sectors can be modified.
- Runs a non-destructive boot self-test on the final 4 KB scratch sector (`0x7FF000`): erases to `0xFF`, programs a 256-byte XOR pattern, and verifies every byte (`LED0` = ON on PASS, `LED1` = ON on FAIL).
- Drops into an interactive `flash> ` UART shell to inspect registers, dump hex/ASCII pages, erase sectors, and write strings.

**Linked Modules:** `sdk::board`, `sdk::mss_drivers`, `dev::sst26`, `dev::bus`

---

## Compatible FPGA Designs
Requires `MSS_SPI_0` routed to the Creative Board flash pins (`J14`=CLK, `J13`=SDI, `K12`=SDO, `J12`=SS0) and `FLASH_SPI_HOLDn` (`G16`) tied high (`VCC`). All four SDK FPGA designs include `sst26_flash.pdc` and the `FLASH_SPI_HOLDn = VCC` tie-off:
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
make gdb-esram APP=03_spi_flash
```

### Flash to 256 KB eNVM
```bash
make flash APP=03_spi_flash FRESH=1
```

---

## Hardware Verification Steps
1. Open your serial terminal at **`115200 8-N-1`**.
2. Confirm the boot self-test passes and `LED0` lights up:
   ```text
   === [03_spi_flash] SST26 SPI0 NOR Flash Demo ===
     Part       : SST26VF064B (8 MB)
     JEDEC ID   : 0xBF 0x26 0x43
     Capacity   : 8192 KB
     Status/Cfg : SR=0x00 CR=0x08
   [TEST] 1/3 Erasing 4 KB sector @ 0x7FF000... OK (all 0xFF)
   [TEST] 2/3 Programming 256-byte pattern... OK
   [TEST] 3/3 Reading back & verifying 256 bytes... PASS!
   ```
3. Exercise the interactive `flash> ` commands:
   - `bpr` — Dumps all 18 bytes of the SST26 Block-Protection Register (confirming `00` unlocked state).
   - `erase 10000` — Erases the 4 KB sector at `0x010000`.
   - `write 10000 Hello SmartFusion2!` — Writes ASCII text into `0x010000`.
   - `read 10000 64` — Displays a formatted hex + ASCII dump verifying the stored string across power cycles.
