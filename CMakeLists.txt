cmake_minimum_required(VERSION 3.22)
project(stm32_base_project C CXX ASM)

# -------------------------------------------------------------
# MCU Settings (STM32F103C8T6)
# -------------------------------------------------------------
# The "stm32ct86" is usually a typo for STM32F103C8T6.
# F103C8T6 falls under the STM32F103xB device line.
set(MCU_FAMILY "STM32F1xx")
set(MCU_MACRO  "STM32F103xB") 
# ARM Cortex-M3, thumb instructions, no FPU
set(MCU_FLAGS  "-mcpu=cortex-m3 -mthumb")

# Append MCU flags to the flags initialized in toolchain.cmake
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS_INIT} ${MCU_FLAGS} -D${MCU_MACRO}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS_INIT} ${MCU_FLAGS} -D${MCU_MACRO}")
set(CMAKE_ASM_FLAGS "${CMAKE_ASM_FLAGS_INIT} ${MCU_FLAGS}")

# -------------------------------------------------------------
# Linker Script
# -------------------------------------------------------------
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/linker/STM32F103C8TX_FLASH.ld)
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS_INIT} ${MCU_FLAGS} -Wl,--print-memory-usage -T ${LINKER_SCRIPT}")

# -------------------------------------------------------------
# Application Sources & Headers
# -------------------------------------------------------------
include_directories(
    include
    src
)

file(GLOB_RECURSE USER_SOURCES "src/*.c" "src/*.cpp")

# -------------------------------------------------------------
# HAL & CMSIS Drivers
# -------------------------------------------------------------
include_directories(
    Drivers/CMSIS/Device/ST/${MCU_FAMILY}/Include
    Drivers/CMSIS/Include
    Drivers/STM32_HAL_Driver/Inc
)

file(GLOB_RECURSE HAL_SOURCES 
    "Drivers/STM32_HAL_Driver/Src/*.c"
)
# Note: Exclude *_template.c files from HAL_SOURCES here:
list(FILTER HAL_SOURCES EXCLUDE REGEX ".*_template\\.c$")

# Find startup script (Assembly)
file(GLOB STARTUP_SCRIPT "startup/*.s")

# -------------------------------------------------------------
# Build Target
# -------------------------------------------------------------
add_executable(${PROJECT_NAME}.elf 
    ${USER_SOURCES} 
    ${HAL_SOURCES} 
    ${STARTUP_SCRIPT}
)

# Create .bin and .hex files
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex ${PROJECT_NAME}.elf ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary ${PROJECT_NAME}.elf ${PROJECT_NAME}.bin
)
