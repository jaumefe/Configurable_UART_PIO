#include <stdio.h>
#include "pio_uart_internal.h"
#include "../include/pio_uart.h"


static uint32_t pio_uart_rx_extract_data(const pio_uart_inst_t *inst, uint32_t raw_frame) {
    uint32_t mask = data_mask(inst->config.data_bits);
    uint32_t data = (raw_frame >> pio_uart_rx_data_shift(inst)) & mask;

    return (inst->config.idle_level == PIO_UART_IDLE_LOW) ? (data ^ mask) : data;
}

static bool pio_uart_rx_parity_ok(const pio_uart_inst_t *inst, uint32_t raw_frame, uint32_t data) {
    if (inst->config.parity == PIO_UART_PARITY_NONE) {
        return true;
    }

    bool expected = false;

    for (uint32_t i = 0; i < (uint32_t)inst->config.data_bits; i++) {
        expected ^= (data >> i) & 1u;
    }

    if (inst->config.parity == PIO_UART_PARITY_ODD) {
        expected = !expected;
    }

    bool received = (raw_frame >> pio_uart_rx_parity_pos(inst)) & 1u;

     if (inst->config.idle_level == PIO_UART_IDLE_LOW) {
        received ^= 1u;
    }

    return received == expected;
}

static bool pio_uart_rx_framing_ok(const pio_uart_inst_t *inst, uint32_t raw_frame) {
    uint32_t stop_level = (inst->config.idle_level == PIO_UART_IDLE_HIGH) ? 1u : 0u;

    uint32_t first_stop = pio_uart_rx_first_stop_pos(inst);

    for (uint32_t bit = first_stop; bit < 32u; bit++) {
        uint32_t received = (raw_frame >> bit) & 1u;

        if (received != stop_level) {
            return false;
        }
    }

    return true;
}

static pio_uart_frame_error_t pio_uart_rx_decode_frame(const pio_uart_inst_t *inst, uint32_t raw_frame, uint32_t *data) {
    pio_uart_frame_error_t errors = PIO_UART_FRAME_ERROR_NONE;
    *data = pio_uart_rx_extract_data(inst, raw_frame);

    if (!pio_uart_rx_parity_ok(inst, raw_frame, *data)) {
        errors |= PIO_UART_FRAME_ERROR_PARITY;
    }

    if (!pio_uart_rx_framing_ok(inst, raw_frame)) {
        errors |= PIO_UART_FRAME_ERROR_FRAMING;
    }

    return errors;
}

pio_uart_frame_error_t pio_uart_read_blocking(const pio_uart_inst_t *inst, uint32_t *data) {
    uint32_t raw_frame = pio_sm_get_blocking(inst->config.pio, inst->config.sm_rx);
    return pio_uart_rx_decode_frame(inst, raw_frame, data);
}