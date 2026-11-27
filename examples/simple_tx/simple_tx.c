#include <stdio.h>
#include "pico/stdlib.h"
#include "../../include/pio_uart.h"

int main(void) {
    stdio_init_all();
    sleep_ms(5000); // Wait for USB to be ready
    pio_uart_inst_t uart_instance;
    pio_uart_config_t config = pio_uart_default_config();

    pio_uart_init_error_t init_result = pio_uart_init(&uart_instance, &config);
    if (init_result != PIO_UART_INIT_ERROR_NONE) {
        printf("Failed to initialize PIO UART: %d\n", init_result);
        return -1;
    }

    while(true) {
        const uint32_t data_to_send[] = {0x41, 0x62, 0x43};
        pio_uart_write_blocking(&uart_instance, data_to_send, sizeof(data_to_send) / sizeof(data_to_send[0]));
        printf("Data sent: A, b, C\n");
        sleep_ms(2000);
    }

    return 0;
}