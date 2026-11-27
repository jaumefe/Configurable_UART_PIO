#include <stdio.h>
#include "pico/stdlib.h"
#include "../../include/pio_uart.h"

int main(void) {
    stdio_init_all();
    sleep_ms(2000); // Wait for USB to be ready
    pio_uart_inst_t uart_instance;
    pio_uart_config_t config = pio_uart_default_config();

    pio_uart_init_error_t init_result = pio_uart_init(&uart_instance, &config);
    if (init_result != PIO_UART_INIT_ERROR_NONE) {
        printf("Failed to initialize PIO UART: %d\n", init_result);
        return -1;
    }

    while(true) {
        uint32_t received_data[1];
        pio_uart_frame_error_t err = pio_uart_read_blocking(&uart_instance, received_data);
        if (err == PIO_UART_FRAME_ERROR_NONE) {
            printf("Received data: 0x%X\n", received_data[0]);
        } else {
            printf("Frame error: %d\n", err);
        }
    }

    return 0;
}