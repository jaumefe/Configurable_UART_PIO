cmake_minimum_required(VERSION 3.13)

include(../pico_sdk_import.cmake)

project(simple_tx C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

add_executable(simple_tx 
    simple_tx.c
    ../../src/pio_uart.c
    ../../src/pio_uart_tx.c
)

target_link_libraries(simple_tx pico_stdlib hardware_pio)

pico_enable_stdio_usb(simple_tx 1)
pico_enable_stdio_uart(simple_tx 0)

pico_add_extra_outputs(simple_tx)