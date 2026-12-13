#!/usr/bin/env python3
"""
qemu-a80.py - QEMU test script for a80 iOS port
"""

import subprocess
import sys
import os

def run_qemu(kernel, dtb, initrd, append_args=""):
    """Run QEMU with a80 machine emulation"""

    # QEMU command for ARM64 machine similar to sdmmagpie
    cmd = [
        'qemu-system-aarch64',
        '-M', 'virt',  # Generic virt machine
        '-cpu', 'cortex-a73',  # Closest to Kryo 470
        '-smp', '8',
        '-m', '2G',
        '-kernel', kernel,
        '-dtb', dtb,
        '-initrd', initrd,
        '-append', append_args,
        '-nographic',
        '-serial', 'stdio',
        '-monitor', 'none',
        '-no-reboot',
    ]

    # Add VirtIO for testing
    cmd.extend([
        '-device', 'virtio-blk-pci,drive=hd0',
        '-drive', 'file=rootfs.img,format=raw,if=none,id=hd0',
    ])

    print(f"Running: {' '.join(cmd)}")
    return subprocess.run(cmd)

def main():
    if len(sys.argv) < 4:
        print(f"Usage: {sys.argv[0]} <kernel> <dtb> <initrd> [append_args]")
        sys.exit(1)

    kernel = sys.argv[1]
    dtb = sys.argv[2]
    initrd = sys.argv[3]
    append_args = sys.argv[4] if len(sys.argv) > 4 else ""

    if not os.path.exists(kernel):
        print(f"Kernel not found: {kernel}")
        sys.exit(1)
    if not os.path.exists(dtb):
        print(f"DTB not found: {dtb}")
        sys.exit(1)
    if not os.path.exists(initrd):
        print(f"Initrd not found: {initrd}")
        sys.exit(1)

    run_qemu(kernel, dtb, initrd, append_args)

if __name__ == '__main__':
    main()