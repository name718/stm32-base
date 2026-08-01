#!/bin/bash
set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${PROJECT_DIR}"

echo "Cleaning up old structure..."
rm -rf src include hardware

echo "Creating new modular structure..."
mkdir -p App Common Driver Inf

echo "Structure created!"
