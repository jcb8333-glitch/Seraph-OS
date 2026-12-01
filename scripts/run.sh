#!/bin/bash

set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
EFI_FILE="$ROOT/build/boot/BOOTX64.EFI"
ESP_DIR="$ROOT/build/esp"

if [ ! -f "$EFI_FILE" ]; then
    echo "Error: BOOTX64.EFI not found. Run ./scripts/build.sh first."
    exit 1
fi

mkdir -p "$ESP_DIR/EFI/BOOT"
cp "$EFI_FILE" "$ESP_DIR/EFI/BOOT/BOOTX64.EFI"

echo "Starting Seraph-OS in QEMU..."

qemu-system-x86_64 \
    -machine q35 \
    -m 2G \
    -drive if=pflash,format=raw,readonly=on,file=/opt/homebrew/share/qemu/edk2-x86_64-code.fd \
    -drive format=raw,file=fat:rw:"$ESP_DIR" \
    -net none \
    -serial stdio \
    -monitor none
