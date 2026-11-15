#ifndef PIO_UART_INTERNAL_H
#define PIO_UART_INTERNAL_H

#include "../include/pio_uart.h"

static inline uint32_t data_mask(uint32_t data_bits) {
    return (1u << data_bits) - 1u;
}

static inline pio_uart_idle_level_t invert_level(pio_uart_idle_level_t level) {
    return (level == PIO_UART_IDLE_LOW) ? PIO_UART_IDLE_HIGH : PIO_UART_IDLE_LOW;
}

static inline uint8_t frame_size_in_bits(const pio_uart_inst_t *inst) {
    return 1 + 
    inst->config.data_bits + 
    inst->config.stop_bits +
    (inst->config.parity != PIO_UART_PARITY_NONE ? 1u : 0u);
}

static inline uint32_t pio_uart_rx_sample_count(const pio_uart_inst_t *inst) {
    return pio_uart_frame_size_in_bits(inst) - 1u; // In RX, bit start is not sampled.
}

static inline uint32_t pio_uart_rx_data_shift(const pio_uart_inst_t *inst) {
    return 32u - pio_uart_rx_sample_count(inst);
}

static inline uint32_t pio_uart_rx_parity_pos(const pio_uart_inst_t *inst) {
    return pio_uart_rx_data_shift(inst) + (uint32_t)inst->config.data_bits;
}

static inline uint32_t pio_uart_rx_first_stop_pos(const pio_uart_inst_t *inst) {
    uint32_t pos = pio_uart_rx_data_shift(inst) + (uint32_t)inst->config.data_bits;

    if (inst->config.parity != PIO_UART_PARITY_NONE) {
        pos++;
    }

    return pos;
}

#endif // PIO_UART_INTERNAL_H