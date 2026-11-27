#include <stdio.h>
#include "pio_uart_internal.h"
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
    config.rx_pull = PIO_UART_PULL_AUTO;
    return config; 
}

pio_uart_init_error_t pio_uart_init(pio_uart_inst_t *inst, const pio_uart_config_t *config) {
    if (config->pio == PIO_UART_PIO_AUTO) {
        inst->config.pio = pio0; // Default to pio0
    } else {
        inst->config.pio = config->pio;
    }

    if (config->sm_tx == PIO_UART_SM_AUTO) {
        inst->config.sm_tx = pio_claim_unused_sm(inst->config.pio, true);
        if (inst->config.sm_tx == (uint)-1) {
            return PIO_UART_INIT_ERROR_SM_CLAIM_FAILED; // Failed to claim a state machine
        }
    } else {
        inst->config.sm_tx = config->sm_tx;
        if (pio_sm_is_claimed(inst->config.pio, inst->config.sm_tx)) {
            return PIO_UART_INIT_ERROR_SM_CLAIM_FAILED; // Specified state machine is not available
        }
    }

    if (config->sm_rx == PIO_UART_SM_AUTO) {
        inst->config.sm_rx = pio_claim_unused_sm(inst->config.pio, true);
        if (inst->config.sm_rx == (uint)-1) {
            return PIO_UART_INIT_ERROR_SM_CLAIM_FAILED; // Failed to claim a state machine
        }
    } else {
        inst->config.sm_rx = config->sm_rx;
        if (pio_sm_is_claimed(inst->config.pio, inst->config.sm_rx)) {
            return PIO_UART_INIT_ERROR_SM_CLAIM_FAILED; // Specified state machine is not available
        }
    }

    if (config->pin_tx == config->pin_rx) {
        return PIO_UART_INIT_ERROR_TX_RX_PIN_CONFLICT; // TX and RX pins cannot be the same
    }

    inst->config.pin_tx = config->pin_tx;
    inst->config.pin_rx = config->pin_rx;
    inst->config.baudrate = config->baudrate;
    inst->config.data_bits = config->data_bits;
    inst->config.stop_bits = config->stop_bits;
    inst->config.parity = config->parity;
    inst->config.idle_level = config->idle_level;
    inst->config.rx_pull = config->rx_pull;
    uint8_t frame_size = frame_size_in_bits(inst);

    pio_uart_idle_level_t idle_level = config->idle_level;
    uint16_t uart_tx_prog_instr[] = {
        pio_encode_out(pio_pins, 1),
    };

    size_t uart_tx_prog_instr_size = sizeof(uart_tx_prog_instr) / sizeof(uart_tx_prog_instr[0]);

    struct pio_program uart_tx_program = {
        .instructions = uart_tx_prog_instr,
        .length = uart_tx_prog_instr_size,
        .origin = 0
    };

    uint tx_offset;
    if (pio_can_add_program(inst->config.pio, &uart_tx_program)) {
        tx_offset = pio_add_program(inst->config.pio, &uart_tx_program);
    } else {
        return PIO_UART_INIT_ERROR_ADD_PROGRAM_FAILED; // Failed to add program
    }

    pio_gpio_init(inst->config.pio, inst->config.pin_tx);
    pio_sm_set_consecutive_pindirs(inst->config.pio, inst->config.sm_tx, inst->config.pin_tx, 1, true);
    pio_sm_config tx_config = pio_get_default_sm_config();
    sm_config_set_out_pins(&tx_config, inst->config.pin_tx, 1);
    sm_config_set_out_shift(&tx_config, true, true, frame_size);
    sm_config_set_wrap(&tx_config, tx_offset, tx_offset);
    float tx_div = (float)clock_get_hz(clk_sys) / (inst->config.baudrate);
    sm_config_set_clkdiv(&tx_config, tx_div);
    pio_sm_init(inst->config.pio, inst->config.sm_tx, tx_offset, &tx_config);
    pio_sm_set_enabled(inst->config.pio, inst->config.sm_tx, true);
    inst->is_tx_initialized = true;

     
    uint16_t uart_rx_prog_instr[] = {
        pio_encode_set(pio_x, (frame_size - 1) - 1), // Removing start bit
        pio_encode_wait_gpio(invert_level(idle_level), inst->config.pin_rx) | pio_encode_delay(5),
        pio_encode_in(pio_pins, 1),
        pio_encode_jmp_x_dec(2) | pio_encode_delay(2),
    };
    size_t uart_rx_prog_instr_size = sizeof(uart_rx_prog_instr) / sizeof(uart_rx_prog_instr[0]);

    struct pio_program uart_rx_program = {
        .instructions = uart_rx_prog_instr,
        .length = uart_rx_prog_instr_size,
        .origin = tx_offset + uart_tx_prog_instr_size // Place RX program after TX program
    };

    uint rx_offset;
    if (pio_can_add_program(inst->config.pio, &uart_rx_program)) {
        rx_offset = pio_add_program(inst->config.pio, &uart_rx_program);
    } else {
        return PIO_UART_INIT_ERROR_ADD_PROGRAM_FAILED; // Failed to add program
    }

    pio_gpio_init(inst->config.pio, inst->config.pin_rx);
    switch (inst->config.rx_pull) {
    case PIO_UART_PULL_UP:
        gpio_pull_up(inst->config.pin_rx);
        break;
    case PIO_UART_PULL_DOWN:
        gpio_pull_down(inst->config.pin_rx);
        break;
    case PIO_UART_PULL_NONE:
        gpio_disable_pulls(inst->config.pin_rx);
        break;
    case PIO_UART_PULL_AUTO:
    default:
        if (inst->config.idle_level == PIO_UART_IDLE_HIGH) {
            gpio_pull_up(inst->config.pin_rx);
        } else {
            gpio_pull_down(inst->config.pin_rx);
        }
        break;
    }
    pio_sm_set_consecutive_pindirs(inst->config.pio, inst->config.sm_rx, inst->config.pin_rx, 1, false);
    pio_sm_config rx_config = pio_get_default_sm_config();
    sm_config_set_in_pins(&rx_config, inst->config.pin_rx);
    sm_config_set_in_shift(&rx_config, true, true, frame_size-1);
    sm_config_set_wrap(&rx_config, rx_offset, rx_offset+uart_rx_prog_instr_size-1);
    float rx_div = (float) (clock_get_hz(clk_sys) / (inst->config.baudrate * 4));
    sm_config_set_clkdiv(&rx_config, rx_div);
    pio_sm_init(inst->config.pio, inst->config.sm_rx, rx_offset, &rx_config);
    pio_sm_set_enabled(inst->config.pio, inst->config.sm_rx, true);
    inst->is_rx_initialized = true;

    return PIO_UART_INIT_ERROR_NONE;
}