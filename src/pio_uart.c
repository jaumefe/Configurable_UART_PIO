#include <stdio.h>
#include "../include/pio_uart.h"
#include "hardware/clocks.h"

pio_uart_config_t pio_uart_default_config(void) {
    pio_uart_config_t config;
    config.pio = PIO_UART_PIO_AUTO;
    config.sm_tx = PIO_UART_SM_AUTO;
    config.sm_rx = PIO_UART_SM_AUTO;
    config.pin_tx = 0;
    config.pin_rx = 1;
    config.baudrate = 115200;
    config.data_bits = PIO_UART_DATA_BITS_8;
    config.stop_bits = PIO_UART_STOP_BITS_1;
    config.parity = PIO_UART_PARITY_NONE;
    config.idle_level = PIO_UART_IDLE_HIGH;
    return config; 
}

static inline uint8_t frame_size_in_bits(pio_uart_inst_t *inst) {
    uint8_t size = 1 + inst->config.data_bits + inst->config.stop_bits; //start bit + data bits + stop bits
    if (inst->config.parity != PIO_UART_PARITY_NONE) {
        size += 1; // Add parity bit
    }
    return size;
}

pio_uart_error_t pio_uart_init(pio_uart_inst_t *inst, const pio_uart_config_t *config) {
    if (config->pio == PIO_UART_PIO_AUTO) {
        inst->config.pio = pio0; // Default to pio0
    } else {
        inst->config.pio = config->pio;
    }

    if (config->sm_tx == PIO_UART_SM_AUTO) {
        inst->config.sm_tx = pio_claim_unused_sm(inst->config.pio, true);
        if (inst->config.sm_tx == (uint)-1) {
            return PIO_UART_ERROR_SM_CLAIM_FAILED; // Failed to claim a state machine
        }
    } else {
        inst->config.sm_tx = config->sm_tx;
        if (pio_sm_is_claimed(inst->config.pio, inst->config.sm_tx)) {
            return PIO_UART_ERROR_SM_CLAIM_FAILED; // Specified state machine is not available
        }
    }

    if (config->sm_rx == PIO_UART_SM_AUTO) {
        inst->config.sm_rx = pio_claim_unused_sm(inst->config.pio, true);
        if (inst->config.sm_rx == (uint)-1) {
            return PIO_UART_ERROR_SM_CLAIM_FAILED; // Failed to claim a state machine
        }
    } else {
        inst->config.sm_rx = config->sm_rx;
        if (!pio_sm_is_claimed(inst->config.pio, inst->config.sm_rx)) {
            return PIO_UART_ERROR_SM_CLAIM_FAILED; // Specified state machine is not available
        }
    }

    if (config->pin_tx == config->pin_rx) {
        return PIO_UART_ERROR_TX_RX_PIN_CONFLICT; // TX and RX pins cannot be the same
    }

    inst->config.pin_tx = config->pin_tx;
    inst->config.pin_rx = config->pin_rx;
    inst->config.baudrate = config->baudrate;
    inst->config.data_bits = config->data_bits;
    inst->config.stop_bits = config->stop_bits;
    inst->config.parity = config->parity;
    inst->config.idle_level = config->idle_level;
    uint8_t frame_size = frame_size_in_bits(inst);

    pio_uart_idle_level_t idle_level = config->idle_level;
    pio_uart_data_bits_t data_bits = config->data_bits;
    uint16_t uart_tx_prog_instr[] = {
        pio_encode_out(pio_pins, 1),
    };

    size_t uart_tx_prog_instr_size = sizeof(uart_tx_prog_instr) / sizeof(uart_tx_prog_instr[0]);

    struct pio_program uart_tx_program = {
        .instructions = uart_tx_prog_instr,
        .length = uart_tx_prog_instr_size,
        .origin = -1
    };

    uint offset;
    if (pio_can_add_program(inst->config.pio, &uart_tx_program)) {
        offset = pio_add_program(inst->config.pio, &uart_tx_program);
    } else {
        return PIO_UART_ERROR_ADD_PROGRAM_FAILED; // Failed to add program
    }

    pio_gpio_init(inst->config.pio, inst->config.pin_tx);
    pio_sm_set_consecutive_pindirs(inst->config.pio, inst->config.sm_tx, inst->config.pin_tx, 1, true);
    pio_sm_config tx_config = pio_get_default_sm_config();
    sm_config_set_out_pins(&tx_config, inst->config.pin_tx, 1);
    sm_config_set_out_shift(&tx_config, true, true, frame_size);
    sm_config_set_wrap(&tx_config, offset, offset);
    float tx_div = (float)clock_get_hz(clk_sys) / (inst->config.baudrate);
    sm_config_set_clkdiv(&tx_config, tx_div);
    pio_sm_init(inst->config.pio, inst->config.sm_tx, offset, &tx_config);
    pio_sm_set_enabled(inst->config.pio, inst->config.sm_tx, true);
    inst->is_tx_initialized = true;

    return PIO_UART_ERROR_NONE;
}

static inline pio_uart_idle_level_t invert_level(pio_uart_idle_level_t level) {
    return (level == PIO_UART_IDLE_LOW) ? PIO_UART_IDLE_HIGH : PIO_UART_IDLE_LOW;
}

