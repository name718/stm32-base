#!/bin/bash
set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"

# Create build directory if it doesn't exist
mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"

# Configure with CMake and Ninja
echo "Configuring project..."
cmake -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_TOOLCHAIN_FILE="${PROJECT_DIR}/cmake/toolchain.cmake" -DCMAKE_BUILD_TYPE=Debug ..

# Build
echo "Building project..."
ninja

echo "Build successful! Binaries are in ${BUILD_DIR}"
