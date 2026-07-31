#!/bin/bash
set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TEMP_DIR="/tmp/stm32cubef1_tmp"

echo "Downloading official STM32CubeF1 firmware package..."
rm -rf "${TEMP_DIR}"
git clone --depth 1 https://github.com/STMicroelectronics/STM32CubeF1.git "${TEMP_DIR}"

cd "${TEMP_DIR}"
echo "Fetching HAL and CMSIS Device submodules..."
git submodule update --init --depth 1 Drivers/STM32F1xx_HAL_Driver Drivers/CMSIS/Device/ST/STM32F1xx

echo "Copying HAL Drivers..."
mkdir -p "${PROJECT_DIR}/Drivers/STM32_HAL_Driver"
cp -r "${TEMP_DIR}/Drivers/STM32F1xx_HAL_Driver/Inc" "${PROJECT_DIR}/Drivers/STM32_HAL_Driver/"
cp -r "${TEMP_DIR}/Drivers/STM32F1xx_HAL_Driver/Src" "${PROJECT_DIR}/Drivers/STM32_HAL_Driver/"

echo "Copying CMSIS Device Headers..."
mkdir -p "${PROJECT_DIR}/Drivers/CMSIS/Device/ST/STM32F1xx/Include"
cp -r "${TEMP_DIR}/Drivers/CMSIS/Device/ST/STM32F1xx/Include/"* "${PROJECT_DIR}/Drivers/CMSIS/Device/ST/STM32F1xx/Include/"

echo "Copying CMSIS Core Headers..."
mkdir -p "${PROJECT_DIR}/Drivers/CMSIS/Include"
cp -r "${TEMP_DIR}/Drivers/CMSIS/Include/"* "${PROJECT_DIR}/Drivers/CMSIS/Include/"

echo "Copying GCC Startup Script for STM32F103xB..."
cp "${TEMP_DIR}/Drivers/CMSIS/Device/ST/STM32F1xx/Source/Templates/gcc/startup_stm32f103xb.s" "${PROJECT_DIR}/startup/"

echo "Setting up templates..."
if [ ! -f "${PROJECT_DIR}/include/stm32f1xx_hal_conf.h" ]; then
    cp "${TEMP_DIR}/Drivers/STM32F1xx_HAL_Driver/Inc/stm32f1xx_hal_conf_template.h" "${PROJECT_DIR}/include/stm32f1xx_hal_conf.h"
fi

if [ ! -f "${PROJECT_DIR}/src/stm32f1xx_it.c" ]; then
    cp "${TEMP_DIR}/Projects/STM32F103RB-Nucleo/Templates/Src/stm32f1xx_it.c" "${PROJECT_DIR}/src/"
    cp "${TEMP_DIR}/Projects/STM32F103RB-Nucleo/Templates/Inc/stm32f1xx_it.h" "${PROJECT_DIR}/include/"
    cp "${TEMP_DIR}/Projects/STM32F103RB-Nucleo/Templates/Src/system_stm32f1xx.c" "${PROJECT_DIR}/src/"
fi

echo "Cleaning up..."
rm -rf "${TEMP_DIR}"

echo "HAL and CMSIS Drivers have been successfully installed to ${PROJECT_DIR}/Drivers/"
