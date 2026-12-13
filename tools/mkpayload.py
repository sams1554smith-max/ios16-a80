#!/usr/bin/env python3
"""
mkpayload.py - Pack kernel + ADT + bootargs into payload for a80-shim
Based on ios-sweet mkpayload.py
"""

import struct
import sys
import os

PAYLOAD_MAGIC = 0x41383050  # 'A80P'
PAYLOAD_VERSION = 1

def pack_payload(kernel_path, adt_path, bootargs_path, output_path):
    with open(kernel_path, 'rb') as f:
        kernel = f.read()
    with open(adt_path, 'rb') as f:
        adt = f.read()
    with open(bootargs_path, 'rb') as f:
        bootargs = f.read()

    header = struct.pack('>IIQQQQ',
        PAYLOAD_MAGIC, PAYLOAD_VERSION,
        0, 0,  # kernel_offset, kernel_size (will fill)
        0, 0)  # adt_offset, adt_size (will fill)

    kernel_offset = len(header)
    kernel_size = len(kernel)
    adt_offset = kernel_offset + kernel_size
    adt_size = len(adt)
    bootargs_offset = adt_offset + adt_size
    bootargs_size = len(bootargs)

    # Re-pack header with correct offsets
    header = struct.pack('>IIQQQQ',
        PAYLOAD_MAGIC, PAYLOAD_VERSION,
        kernel_offset, kernel_size,
        adt_offset, adt_size)

    with open(output_path, 'wb') as f:
        f.write(header)
        f.write(kernel)
        f.write(adt)
        f.write(bootargs)

    print(f"Packed payload: {output_path}")
    print(f"  Header: {len(header)} bytes")
    print(f"  Kernel: {kernel_size} bytes at offset 0x{kernel_offset:x}")
    print(f"  ADT: {adt_size} bytes at offset 0x{adt_offset:x}")
    print(f"  Bootargs: {bootargs_size} bytes at offset 0x{bootargs_offset:x}")
    print(f"  Total: {len(header) + kernel_size + adt_size + bootargs_size} bytes")

def main():
    if len(sys.argv) != 5:
        print(f"Usage: {sys.argv[0]} kernel adt bootargs output")
        sys.exit(1)

    pack_payload(sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4])

if __name__ == '__main__':
    main()