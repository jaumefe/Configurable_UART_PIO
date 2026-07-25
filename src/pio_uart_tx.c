#include <stdio.h>
#include "../include/pio_uart.h"

static inline bool pio_uart_calculate_parity(uint32_t data, pio_uart_data_bits_t data_bits) {
    bool parity_bit = false;
    for (uint8_t i = 0; i < data_bits; i++) {
        parity_bit ^= (data >> i) & 1u;
    }
    return parity_bit; // Even parity
}

static uint32_t pio_uart_build_frame(pio_uart_inst_t *inst, const uint32_t data) {
    uint32_t frame = 0;
    uint8_t pos = 0;
    // Start bit
    frame |= (inst->config.idle_level == PIO_UART_IDLE_HIGH) ? 0u : 1u;
    pos++;


    uint32_t data_mask = (1u << inst->config.data_bits) - 1;
    frame |= (data & data_mask) << pos; // Mask the data to the specified number of data bits
    pos += inst->config.data_bits;
    
    // Parity
    bool parity_bit = false;

    if (inst->config.parity != PIO_UART_PARITY_NONE) {
        parity_bit = pio_uart_calculate_parity(data, inst->config.data_bits);
        if (inst->config.parity == PIO_UART_PARITY_ODD) {
            parity_bit = !parity_bit; // Invert for odd parity
        }
        frame |= (uint32_t)parity_bit << pos;
        pos++;
    }

    if (inst->config.stop_bits == PIO_UART_STOP_BITS_2) {
        frame |= 0b11 << pos; // Add two stop bits
        pos += 2;
    } else {
        frame |= 0b1 << pos; // Add one stop bit
        pos++;
    }

    uint32_t frame_mask = (1u << pos) - 1;

    if (inst->config.idle_level == PIO_UART_IDLE_LOW) {
        frame ^= frame_mask; // Invert frame for idle low
    }
    return frame & frame_mask; // Mask the frame to the correct number of bits
}

void pio_uart_write_blocking(pio_uart_inst_t *inst, const uint32_t *data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        printf("Sending data: 0x%X\n", data[i]);
        uint32_t frame = pio_uart_build_frame(inst, data[i]);
        printf("Built frame: 0x%X\n", frame);
        pio_sm_put_blocking(inst->config.pio, inst->config.sm_tx, frame);
        printf("Frame sent: 0x%X\n", frame);
    }
}