#!/usr/bin/env python3
"""
Create Android boot.img v2 format
Based on Android boot image header v2 specification
"""

import struct
import sys
import os

def create_bootimg_v2(kernel_path, ramdisk_path, output_path,
                      base=0x40000000, pagesize=4096,
                      kernel_offset=0x00008000, ramdisk_offset=0x01000000,
                      dtb_offset=0x00f00000, tags_offset=0x00000100,
                      header_version=2, os_version="16.0.0", os_patch_level="2026-10",
                      cmdline=""):

    with open(kernel_path, 'rb') as f:
        kernel = f.read()
    with open(ramdisk_path, 'rb') as f:
        ramdisk = f.read()

    # Pad to page size
    def pad_to_page(data, pagesize):
        remainder = len(data) % pagesize
        if remainder:
            data += b'\x00' * (pagesize - remainder)
        return data

    kernel = pad_to_page(kernel, pagesize)
    ramdisk = pad_to_page(ramdisk, pagesize)

    kernel_size = len(kernel)
    ramdisk_size = len(ramdisk)

    # Calculate header size (v2 header is 1660 bytes, but we need space for recovery_dtbo if present)
    header_size = 1660  # v2 header size
    header_pages = (header_size + pagesize - 1) // pagesize

    # Boot image header v2
    # https://source.android.com/docs/core/architecture/bootloader/boot-image-header

    magic = b'ANDROID!'
    kernel_addr = base + kernel_offset
    ramdisk_addr = base + ramdisk_offset
    dtb_addr = base + dtb_offset
    tags_addr = base + tags_offset

    # OS version and patch level
    os_version_bytes = os_version.encode('ascii')[:11].ljust(11, b'\x00')
    os_patch_level_bytes = os_patch_level.encode('ascii')[:11].ljust(11, b'\x00')

    # Header v2 format (1660 bytes)
    header = struct.pack(
        '<8s'      # magic
        '10I'      # kernel_size, ramdisk_size, dtb_size, kernel_addr, ramdisk_addr, dtb_addr, tags_addr, page_size, header_version, reserved
        '11s'      # os_version
        '11s'      # os_patch_level
        '512s'     # cmdline
        '32s'      # sha1
        'I'        # extra_cmdline_size
        '1024s'    # extra_cmdline
        'I'        # recovery_dtbo_size
        'I'        # recovery_dtbo_offset
        'I'        # header_size
    ,
        magic,
        kernel_size,
        ramdisk_size,
        0,  # dtb_size
        kernel_addr,
        ramdisk_addr,
        dtb_addr,
        tags_addr,
        pagesize,
        header_version,
        0,  # reserved (os_version high bytes in v1)
        os_version_bytes,
        os_patch_level_bytes,
        cmdline.encode('ascii')[:511].ljust(512, b'\x00'),
        b'\x00' * 32,  # sha1
        0,  # extra_cmdline_size
        b'\x00' * 1024,  # extra_cmdline
        0,  # recovery_dtbo_size
        0,  # recovery_dtbo_offset
        header_size
    )

    # Pad header to page size
    header = pad_to_page(header, pagesize)

    # Write boot image
    with open(output_path, 'wb') as f:
        f.write(header)
        f.write(kernel)
        f.write(ramdisk)

    print(f"Created boot.img v2: {output_path}")
    print(f"  Header: {len(header)} bytes ({header_pages} pages)")
    print(f"  Kernel: {kernel_size} bytes")
    print(f"  Ramdisk: {ramdisk_size} bytes")
    print(f"  Total: {len(header) + kernel_size + ramdisk_size} bytes")

    return output_path

def main():
    if len(sys.argv) < 4:
        print(f"Usage: {sys.argv[0]} <kernel> <ramdisk> <output> [cmdline]")
        sys.exit(1)

    kernel = sys.argv[1]
    ramdisk = sys.argv[2]
    output = sys.argv[3]
    cmdline = sys.argv[4] if len(sys.argv) > 4 else ""

    create_bootimg_v2(kernel, ramdisk, output, cmdline=cmdline)

if __name__ == '__main__':
    main()