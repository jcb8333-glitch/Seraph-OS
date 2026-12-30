#!/bin/bash

set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

echo "Building Seraph-OS kernel..."

make -C "$ROOT/kernel" clean
make -C "$ROOT/kernel"

echo "Building Seraph-OS bootloader..."

make -C "$ROOT/arch/x86/boot" clean
make -C "$ROOT/arch/x86/boot"

echo "Build completed successfully."
