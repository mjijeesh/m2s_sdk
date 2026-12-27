# Example 04: `04_timer` — Dual-Timer Architecture (SysTick + MSS Timer 1 ISR)

## Overview
Demonstrates concurrent use of two independent hardware timers on the SmartFusion2:
1. **Cortex-M3 `SysTick` (`1000 Hz` / `1 ms`):** Drives non-blocking cooperative tasks in `main()`—toggling `LED0` every `250 ms` and printing telemetry every `1000 ms`.
2. **MSS Hardware `Timer 1` (`MSS_TIM1` in Periodic Mode @ `2 Hz` / `500 ms`):** Fires `Timer1_IRQHandler` via the NVIC (`Timer1_IRQn`) to toggle `LED1` directly in hardware interrupt context.
*(Note: `dev::bus` reserves `MSS_TIM2` for blocking delays, keeping `SysTick` and `MSS_TIM1` conflict-free.)*

**Linked Modules:** `sdk::board`, `sdk::mss_drivers`

---

## Compatible FPGA Designs
Works on **all** Creative Board FPGA designs (`100 MHz` `M3_CLK` / `PCLK0`):
- `DESIGN=basic`
- `DESIGN=ili9488_maxtouch`
- `DESIGN=ili9488_maxtouch_ddr` *(with `make fpga-copy-fw` + `MEM=envm`)*
- `DESIGN=hx8347d_xpt2046`

---

## Build, Flash & Debug Commands

```bash
# eSRAM RAM debug:
make gdb-esram APP=04_timer

# eNVM Flash:
make flash APP=04_timer FRESH=1
```

---

## Hardware Verification Steps
1. Observe **`LED0`** toggling 4 times per second (`250 ms`) and **`LED1`** toggling twice per second (`500 ms`).
2. Check the `115200 8-N-1` serial console output once per second—`tim1_irqs` increments by `2` for every `1000 ms` of `SysTick` uptime:
   ```text
   [04_timer] SysTick (1ms -> LED0 @ 250ms) + MSS_TIM1 (500ms -> LED1)
   ms=1000 | tim1_irqs=2
   ms=2000 | tim1_irqs=4
   ms=3000 | tim1_irqs=6
   ```
