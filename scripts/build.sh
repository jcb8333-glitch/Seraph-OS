#!/bin/bash

set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

echo "Building Seraph-OS bootloader..."

make -C "$ROOT/arch/x86/boot" clean
make -C "$ROOT/arch/x86/boot"

echo "Build completed successfully."
