# file-format: 1.0.0
cmake_minimum_required(VERSION 3.30)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_C_COMPILER_FORCED TRUE)
set(CMAKE_CXX_COMPILER_FORCED TRUE)

include(cmake/target.cmake)
include(cmake/${TOOLCHAIN_FILE})

project(can_relay_card)
add_executable(can_relay_card)
enable_language(C CXX ASM)
include(cmake/files.cmake)
include(cmake/flags.cmake)
include(cmake/components.cmake)

# Stubs to be able to add compiler flag overrides, e.g. -Os
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
  # Add additional source files here
)

target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional include directories here
)

target_compile_definitions(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional defined symbols here
)

target_compile_options(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional compiler flags here
)

target_link_options(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional linker flags here
)

target_link_directories(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional linker search directories here
)

target_link_libraries(${CMAKE_PROJECT_NAME} PUBLIC
  # Add additional linker libraries here
)

set_property(TARGET can_relay_card APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_SOURCE_DIR}/user_modifiable/Device/STM32C552CET6/stm32c552xe_flash.ld")
set(N2K lib/NMEA2000-STM32)
target_sources(can_relay_card PRIVATE app/relay.c app/settings_store.c
    ${N2K}/src/n2k.c ${N2K}/src/n2k_persistence.c ${N2K}/src/n2k_m24c04.c
    ${N2K}/ports/stm32/n2k_stm32_hal2.c)
target_include_directories(can_relay_card PRIVATE app ${N2K}/include ${N2K}/ports/stm32)
add_custom_command(TARGET can_relay_card POST_BUILD
    COMMAND arm-none-eabi-objcopy -O binary $<TARGET_FILE:can_relay_card> relay.bin)

add_subdirectory(bootloader)
target_include_directories(can_relay_card PRIVATE bootloader/include)

option(RELAY_COIL_BENCH "Unloaded UART K1 test only" OFF)
if(RELAY_COIL_BENCH)
    if(NOT RELAY_UART)
        message(FATAL_ERROR "Coil bench requires UART")
    endif()
    target_sources(can_relay_card PRIVATE app/coil_bench.c)
    target_compile_definitions(can_relay_card PRIVATE RELAY_COIL_BENCH=1)
else()
    target_sources(can_relay_card PRIVATE app/coil_drive.c)
endif()

option(RELAY_UART "Enable J9 bench console in the development image" OFF)
if(RELAY_UART)
    target_sources(can_relay_card PRIVATE app/console.c app/uart.c)
    target_compile_definitions(can_relay_card PRIVATE RELAY_UART=1)
endif()
