#!/bin/bash
# a80-shim build script for Qualcomm sdmmagpie
# Based on ios-sweet shim/build.sh

set -euo pipefail

TOOLCHAIN=aarch64-linux-gnu-
CC=${TOOLCHAIN}gcc
LD=${TOOLCHAIN}ld
OBJCOPY=${TOOLCHAIN}objcopy

CFLAGS="-ffreestanding -nostdlib -Wall -Wextra -O2 -mgeneral-regs-only -I."
LDFLAGS="-T shim.ld -nostdlib"

SRCS="start.S shim.c console.c mmu.c fdt.c ufs.c loader.c"
OBJS=""

echo "Building a80-shim for Qualcomm sdmmagpie (Galaxy A80)..."

for src in $SRCS; do
    obj=${src%.*}.o
    echo "  Compiling $src..."
    $CC $CFLAGS -c $src -o $obj
    OBJS="$OBJS $obj"
done

echo "Linking..."
$LD $LDFLAGS $OBJS -o shim.elf
$OBJCOPY -O binary shim.elf shim.bin

echo "Built shim.bin ($(stat -c%s shim.bin) bytes)"
echo ""
echo "To create Android boot.img v2:"
echo "  mkbootimg --kernel shim.bin --ramdisk payload.bin \\"
echo "    --base 0x40000000 --pagesize 4096 \\"
echo "    --kernel_offset 0x00008000 --ramdisk_offset 0x01000000 \\"
echo "    --dtb_offset 0x00f00000 --tags_offset 0x00000100 \\"
echo "    --header_version 2 --os_version 16.0.0 --os_patch_level 2026-10 \\"
echo "    -o shim-boot.img"
echo ""
echo "Or use mkpayload.py to create payload.bin from kernel + ADT + bootargs"