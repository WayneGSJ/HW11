# HW11 – STM32 & Pico2W UART Bridge

## Overview

This project establishes a bidirectional UART communication bridge between a **STM32C092 Nucleo-64** board and a **Raspberry Pi Pico2W**. Text typed into either board's serial monitor appears in the other board's serial monitor, passing through both microcontrollers transparently.

```
PC Serial Monitor A          PC Serial Monitor B
  (COM4 – STM32 VCP)           (COM5 – Pico2W USB)
         │                              │
         │ USART2 (PA2/PA3)             │ USB CDC
         ▼                              ▼
   ┌──────────┐   USART1 (PA0/PA1)   ┌──────────┐
   │  STM32   │ ◄──────────────────► │  Pico2W  │
   │ C092     │      115200 8N1      │  (uart0) │
   └──────────┘                      └──────────┘
```

---

## Hardware

| Component | Details |
|---|---|
| STM32 board | STM32C092 Nucleo-64 |
| Pico board | Raspberry Pi Pico2W |
| Connection | 3 wires (TX, RX, GND) |

### Wiring

| STM32 Pin | Pico2W Pin | Signal |
|---|---|---|
| PA0 (USART1 TX) | GP1 (UART0 RX) | STM32 → Pico |
| PA1 (USART1 RX) | GP0 (UART0 TX) | Pico → STM32 |
| GND | GND | Common ground |

> **Important:** TX and RX must be cross-connected (STM32 TX → Pico RX, and vice versa).

---

## Software

### STM32 (`HW11_STM32_intro/`)

- **IDE:** STM32CubeIDE
- **HAL:** STM32C0xx HAL
- **USART2** (PA2=TX, PA3=RX, AF1): connects to ST-Link VCP → PC serial monitor
- **USART1** (PA0=TX, PA1=RX, AF4): connects to Pico2W hardware UART
- Both UARTs run at **115200 baud, 8N1**
- Uses **interrupt-driven RX** (`HAL_UART_Receive_IT`) with a **ring buffer** to decouple RX and TX, avoiding HAL state machine conflicts
- `HAL_UART_RxCpltCallback`: pushes received byte into ring buffer and re-arms interrupt
- `HAL_UART_TxCpltCallback`: sends next byte from ring buffer using `HAL_UART_Transmit_IT`

Key files modified:
```
Core/Src/main.c                  – main logic, ring buffer, callbacks
Core/Src/stm32c0xx_hal_msp.c    – GPIO + NVIC config for USART1 and USART2
Core/Src/stm32c0xx_it.c         – USART1_IRQHandler, USART2_IRQHandler
```

### Pico2W (`HW11_pico_bridge/`)

- **SDK:** Raspberry Pi Pico SDK 2.2.0
- **stdio:** USB only (`pico_enable_stdio_usb = 1`, `stdio_uart = 0`)
- `uart0` initialized manually on GP0/GP1 at 115200 baud
- Main loop:
  - Reads from USB serial (`getchar_timeout_us(0)`) → sends to STM32 via `uart_putc_raw`
  - Drains UART0 RX FIFO (`while uart_is_readable`) → sends to PC via `putchar_raw`
- No `sleep_ms` in main loop to prevent byte loss

Key files:
```
HW11_pico_bridge.c   – main bridge logic
CMakeLists.txt       – build configuration
```

---

## How to Build & Flash

### STM32
1. Open `HW11_STM32_intro/` in STM32CubeIDE
2. Build: `Project → Build All`
3. Flash: `Run → Debug` or `Run → Run`

### Pico2W
1. Open `HW11_pico_bridge/` in VS Code with the Pico extension
2. Build via the CMake extension or run in an admin PowerShell:
   ```powershell
   cd HW11_pico_bridge
   mkdir build && cd build
   cmake .. -G Ninja -DPICO_BOARD=pico2w
   C:\Users\<user>\.pico-sdk\ninja\v1.12.1\ninja.exe
   ```
3. Hold BOOTSEL, plug in Pico, copy `.uf2` from `build/` to the `RPI-RP2` drive

---

## Demo

Open two serial monitors simultaneously:
- **COM4** (STMicroelectronics STLink Virtual COM Port) at 115200 baud
- **COM5** (USB Serial Device / Pico) at 115200 baud

Type text in either monitor — it will appear in the other.

---

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Only first character received | HAL TX/RX state conflict | Use interrupt TX + ring buffer (already implemented) |
| Nothing received at all | NVIC not enabled | Check `HAL_NVIC_EnableIRQ` in `stm32c0xx_hal_msp.c` |
| STM32 green LED flashing fast | `Error_Handler` triggered | Check UART init; rebuild and reflash |
| Pico not appearing as COM port | USB not enumerated | Wait 2s after power-on; check `stdio_usb_init()` |
