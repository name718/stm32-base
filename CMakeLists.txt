cmake_minimum_required(VERSION 3.22)
project(stm32_base_project C CXX ASM)

# -------------------------------------------------------------
# MCU Settings (STM32F103C8T6)
# -------------------------------------------------------------
set(MCU_FAMILY "STM32F1xx")
set(MCU_MACRO  "STM32F103xB") 
set(MCU_FLAGS  "-mcpu=cortex-m3 -mthumb")

# Append MCU flags to the flags initialized in toolchain.cmake
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS_INIT} ${MCU_FLAGS} -D${MCU_MACRO}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS_INIT} ${MCU_FLAGS} -D${MCU_MACRO}")
set(CMAKE_ASM_FLAGS "${CMAKE_ASM_FLAGS_INIT} ${MCU_FLAGS}")

# -------------------------------------------------------------
# Linker Script
# -------------------------------------------------------------
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/startup/STM32F103C8TX_FLASH.ld)
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS_INIT} ${MCU_FLAGS} -Wl,--print-memory-usage -T ${LINKER_SCRIPT} --specs=nano.specs --specs=nosys.specs")

# -------------------------------------------------------------
# Include Directories & Sources (Fully Modular)
# -------------------------------------------------------------
include_directories(
    src/app
    src/middleware/log
    src/driver/hal
    src/driver/platform/stm32f1
)

file(GLOB_RECURSE USER_SOURCES CONFIGURE_DEPENDS
    "src/*.c"
    "src/*.cpp"
)

# -------------------------------------------------------------
# CMSIS Only (NO HAL LIBRARY)
# -------------------------------------------------------------
include_directories(
    lib/cmsis/Device/ST/${MCU_FAMILY}/Include
    lib/cmsis/Include
)

# Find startup script (Assembly)
file(GLOB STARTUP_SCRIPT "startup/*.s")

# -------------------------------------------------------------
# Build Target
# -------------------------------------------------------------
add_executable(${PROJECT_NAME}.elf 
    ${USER_SOURCES} 
    ${STARTUP_SCRIPT}
)

# Create .bin and .hex files
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex ${PROJECT_NAME}.elf ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary ${PROJECT_NAME}.elf ${PROJECT_NAME}.bin
)
