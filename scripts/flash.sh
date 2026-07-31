#!/bin/bash
set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"
# Replace this with your actual target name later
TARGET_NAME="stm32_base_project.bin" 

BIN_FILE="${BUILD_DIR}/${TARGET_NAME}"

if [ ! -f "${BIN_FILE}" ]; then
    echo "Error: Binary not found at ${BIN_FILE}"
    echo "Please run scripts/build.sh first, and ensure TARGET_NAME is set correctly in flash.sh"
    exit 1
fi

echo "Flashing ${BIN_FILE} via st-flash..."
st-flash --reset write "${BIN_FILE}" 0x8000000

echo "Flash complete!"
