#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"

// Hardware UART to STM32
#define UART_ID      uart0
#define BAUD_RATE    115200
#define UART_TX_PIN  0      // GP0 = UART0 TX → STM32 PA1 (USART1 RX)
#define UART_RX_PIN  1      // GP1 = UART0 RX ← STM32 PA0 (USART1 TX)

int main() {
    // Only init USB stdio — do NOT call stdio_init_all() because that
    // also touches uart0 internally and conflicts with our manual uart_init().
    stdio_usb_init();

    // Init hardware UART0 for STM32 communication BEFORE the USB wait,
    // so the UART is ready as soon as STM32 sends anything.
    uart_init(UART_ID, BAUD_RATE);
    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);

    // Disable CR/LF translation so bytes pass through unchanged
    uart_set_translate_crlf(UART_ID, false);

    // Wait for USB to enumerate on the PC (COM5)
    sleep_ms(2000);

    while (1) {
        // 1. PC (USB/COM5) → STM32: non-blocking read from USB stdio
        int ch = getchar_timeout_us(0);
        if (ch != PICO_ERROR_TIMEOUT) {
            uart_putc_raw(UART_ID, (char)ch);
        }

        // 2. STM32 → PC: drain all available bytes from UART FIFO
        //    Use a loop so multiple bytes per iteration are forwarded,
        //    avoids the 1-ms-per-byte loss caused by sleep_ms(1).
        while (uart_is_readable(UART_ID)) {
            char c = uart_getc(UART_ID);
            putchar_raw(c);   // putchar_raw avoids LF→CRLF expansion
        }

        // No sleep here — any delay causes byte loss at 115200 baud
    }

    return 0;
}