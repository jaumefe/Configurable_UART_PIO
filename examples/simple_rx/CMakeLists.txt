cmake_minimum_required(VERSION 3.13)

include(../pico_sdk_import.cmake)

project(simple_rx C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

add_executable(simple_rx 
    simple_rx.c
    ../../src/pio_uart.c
    ../../src/pio_uart_rx.c
)

target_link_libraries(simple_rx pico_stdlib hardware_pio)

pico_enable_stdio_usb(simple_rx 1)
pico_enable_stdio_uart(simple_rx 0)

pico_add_extra_outputs(simple_rx)