cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

set(PICO_BOARD pico_w CACHE STRING "Placa (BitDogLab usa Raspberry Pi Pico W)")

include(pico_sdk_import.cmake)

project(comunicador C CXX ASM)

pico_sdk_init()

add_executable(comunicador
    src/main.c
    src/comunicador.c
    src/configuracao.c
    src/notificacao.c
    src/joystick.c
    src/matriz_led.c
    src/display_oled.c
    src/buzzer.c
)

pico_generate_pio_header(comunicador ${CMAKE_CURRENT_LIST_DIR}/src/ws2812.pio)

target_include_directories(comunicador PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src)
target_compile_options(comunicador PRIVATE -Wall -Wextra)

target_link_libraries(comunicador
    pico_stdlib
    pico_cyw43_arch_lwip_threadsafe_background
    hardware_adc
    hardware_i2c
    hardware_pio
    hardware_pwm
    hardware_flash
    hardware_sync
)

pico_set_program_name(comunicador "Comunicador Assistivo BitDogLab")
pico_set_program_version(comunicador "1.0")

pico_enable_stdio_usb(comunicador 1)
pico_enable_stdio_uart(comunicador 0)

pico_add_extra_outputs(comunicador)
