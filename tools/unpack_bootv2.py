#!/usr/bin/env python3
import struct, sys, os

def unpack(boot_img, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    with open(boot_img, 'rb') as f:
        data = f.read()
    magic = data[:8]
    if magic != b'ANDROID!':
        print("Not a valid Android boot image")
        sys.exit(1)
    hdr = struct.unpack('<8sIIIIIII', data[:36])
    kernel_size = hdr[1]
    ramdisk_size = hdr[2]
    header_size = hdr[4]
    header_version = hdr[6]
    print(f"Boot image header v{header_version}")
    print(f"  kernel_size:  {kernel_size}")
    print(f"  ramdisk_size: {ramdisk_size}")
    print(f"  header_size:  {header_size}")
    kernel_off = header_size
    kernel = data[kernel_off:kernel_off + kernel_size]
    with open(os.path.join(out_dir, 'kernel'), 'wb') as f:
        f.write(kernel)
    print(f"  Extracted kernel to {out_dir}/kernel")
    ramdisk_off = kernel_off + kernel_size
    ramdisk = data[ramdisk_off:ramdisk_off + ramdisk_size]
    with open(os.path.join(out_dir, 'ramdisk'), 'wb') as f:
        f.write(ramdisk)
    print(f"  Extracted ramdisk to {out_dir}/ramdisk")
    if header_version >= 2:
        dtb_off = ramdisk_off + ramdisk_size
        if len(data) > dtb_off:
            dtb_size = struct.unpack('<I', data[40:44])[0]
            dtb = data[dtb_off:dtb_off + dtb_size]
            with open(os.path.join(out_dir, 'dtb'), 'wb') as f:
                f.write(dtb)
            print(f"  Extracted DTB to {out_dir}/dtb ({dtb_size} bytes)")

if __name__ == '__main__':
    if len(sys.argv) != 3:
        print(f"Usage: {sys.argv[0]} <boot.img> <out_dir>")
        sys.exit(1)
    unpack(sys.argv[1], sys.argv[2])
