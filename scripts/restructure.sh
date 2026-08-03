#!/bin/bash
set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${PROJECT_DIR}"

echo "Creating project structure..."
mkdir -p \
    src/app \
    src/middleware/log \
    src/driver/hal \
    src/driver/platform/stm32f1 \
    lib \
    docs/drivers \
    startup

echo "Structure created!"
