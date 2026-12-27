# Example 08: `08_ymodem_flash` — YMODEM UART0 File Loader to SST26 SPI0 Flash

## Overview
Combines the transport-independent `dev::ymodem` receiver (`SOH` 128-byte & `STX` 1024-byte packets with CRC-16-CCITT) and `dev::sst26` to stream binary files, splash images, or data assets from a host PC serial terminal over `MMUART0` (`115200 8-N-1`) directly into the on-board 8 MB **SST26VF064B** SPI NOR flash:
- Erases required 4 KB sectors (or 64 KB blocks below `0x010000`) on the fly during reception.
- Strips trailing `0x1A` YMODEM padding using the exact byte length declared in Block 0.
- Performs a full readback CRC-16 verification across the stored bytes in SST26 flash after `EOT` (`LED0` = solid green on match, `LED1` = red on error).

**Linked Modules:** `dev::sst26`, `dev::ymodem`, `dev::bus`

---

## Compatible FPGA Designs
Works on **all** Creative Board FPGA designs (`MMUART0` + `MSS_SPI0` flash are present in every design):
- `DESIGN=basic`
- `DESIGN=ili9488_maxtouch`
- `DESIGN=ili9488_maxtouch_ddr` *(with `make fpga-copy-fw` + `MEM=envm`)*
- `DESIGN=hx8347d_xpt2046`

---

## Build, Flash & Debug Commands

```bash
# Flash to 256 KB eNVM:
make flash APP=08_ymodem_flash FRESH=1

# Or run directly from 64 KB eSRAM (~12 KB footprint):
make gdb-esram APP=08_ymodem_flash
```

---

## Step-by-Step YMODEM File Transfer Test
1. Open **Tera Term** (or ExtraPuTTY / Minicom) on the Creative Board COM port at **`115200 8-N-1`**.
2. At the `ymodem> ` prompt, type **`rx`** (writes to default flash offset `0x010000`), **`rx 20000`** (custom hex address), or press physical **`SW2`** on the board.
3. The console begins polling with `C` characters (30-second handshake window). In Tera Term, click **File -> Transfer -> YMODEM -> Send...** and select any file.
4. Once the transfer dialog completes, verify the summary report:
   ```text
   [YMODEM OK] Stored 'asset.bin'
     Address   : 0x010000
     Size      : 4820 bytes (packets=5, retries=0)
     Verify    : Wire CRC16=0x8E42 | Flash CRC16=0x8E42 [MATCH]
   ```
5. Type `read 10000 64` to inspect the written flash contents or `verify` to re-run the full-file CRC-16 check at any time.
