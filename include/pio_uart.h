#ifndef PIO_UART_H
#define PIO_UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "hardware/pio.h"

#define PIO_UART_PIO_AUTO   NULL
#define PIO_UART_SM_AUTO    ((uint)-1)

typedef struct pio_uart_config_s pio_uart_config_t;
typedef struct pio_uart_inst_s pio_uart_inst_t;
typedef enum pio_uart_idle_level_e pio_uart_idle_level_t;
typedef enum pio_uart_data_bits_e pio_uart_data_bits_t;
typedef enum pio_uart_stop_bits_e pio_uart_stop_bits_t;
typedef enum pio_uart_parity_e pio_uart_parity_t;
typedef enum pio_uart_pull_e pio_uart_pull_t;
typedef enum pio_uart_init_error_e pio_uart_init_error_t;
typedef enum pio_uart_frame_error_e pio_uart_frame_error_t;

pio_uart_config_t pio_uart_default_config(void);
pio_uart_init_error_t pio_uart_init(pio_uart_inst_t *inst, const pio_uart_config_t *config);
void pio_uart_write_blocking(pio_uart_inst_t *inst, const uint32_t *data, size_t len);
pio_uart_frame_error_t pio_uart_read_blocking(const pio_uart_inst_t *inst, uint32_t *data);

typedef enum pio_uart_idle_level_e {
    PIO_UART_IDLE_LOW = 0,
    PIO_UART_IDLE_HIGH = 1
} pio_uart_idle_level_t;

typedef enum pio_uart_data_bits_e {
    PIO_UART_DATA_BITS_5 = 5,
    PIO_UART_DATA_BITS_6 = 6,
    PIO_UART_DATA_BITS_7 = 7,
    PIO_UART_DATA_BITS_8 = 8,
    PIO_UART_DATA_BITS_9 = 9
} pio_uart_data_bits_t;

typedef enum pio_uart_stop_bits_e {
    PIO_UART_STOP_BITS_1 = 1,
    PIO_UART_STOP_BITS_2 = 2
} pio_uart_stop_bits_t;

typedef enum pio_uart_parity_e {
    PIO_UART_PARITY_NONE = 0,
    PIO_UART_PARITY_EVEN = 1,
    PIO_UART_PARITY_ODD = 2
} pio_uart_parity_t;

typedef enum pio_uart_pull_e {
    PIO_UART_PULL_AUTO = 0, // Match the idle level
    PIO_UART_PULL_NONE,
    PIO_UART_PULL_UP,
    PIO_UART_PULL_DOWN
} pio_uart_pull_t;

typedef enum pio_uart_init_error_e {
    PIO_UART_INIT_ERROR_NONE = 0,
    PIO_UART_INIT_ERROR_SM_CLAIM_FAILED = -1,
    PIO_UART_INIT_ERROR_TX_RX_PIN_CONFLICT = -2,
    PIO_UART_INIT_ERROR_ADD_PROGRAM_FAILED = -3,
} pio_uart_init_error_t;

typedef enum pio_uart_frame_error_e {
    PIO_UART_FRAME_ERROR_NONE    = 0,
    PIO_UART_FRAME_ERROR_PARITY  = 1u << 0,
    PIO_UART_FRAME_ERROR_FRAMING = 1u << 1,
} pio_uart_frame_error_t;

typedef struct pio_uart_frame_s {
    uint32_t data;
    pio_uart_frame_error_t errors;
} pio_uart_frame_t;

typedef struct pio_uart_config_s {
    PIO pio;
    uint sm_tx;
    uint sm_rx;

    uint pin_tx;
    uint pin_rx;
    uint baudrate;
    pio_uart_data_bits_t data_bits;
    pio_uart_stop_bits_t stop_bits;
    pio_uart_parity_t parity;
    pio_uart_idle_level_t idle_level;
    pio_uart_pull_t rx_pull;
} pio_uart_config_t;

typedef struct pio_uart_inst_s {
    pio_uart_config_t config;
    bool is_tx_initialized;
    bool is_rx_initialized;
} pio_uart_inst_t;

#endif // PIO_UART_H