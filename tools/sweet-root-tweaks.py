#!/usr/bin/env python3
"""
sweet-root-tweaks.py - Apply iOS rootfs tweaks for bare-metal boot
Based on ios-sweet sweet-root-tweaks.py
"""

import os
import sys
import plistlib
import shutil

def tweak_rootfs(rootfs_path):
    print(f"Tweaking rootfs at: {rootfs_path}")

    # 1. Disable AMFI (Apple Mobile File Integrity)
    amfi_path = os.path.join(rootfs_path, 'System/Library/LaunchDaemons/com.apple.amfid.plist')
    if os.path.exists(amfi_path):
        with open(amfi_path, 'rb') as f:
            plist = plistlib.load(f)
        plist['Disabled'] = True
        with open(amfi_path, 'wb') as f:
            plistlib.dump(plist, f)
        print("  Disabled AMFI")

    # 2. Disable sandbox
    sandbox_path = os.path.join(rootfs_path, 'System/Library/Sandbox/Profiles')
    if os.path.exists(sandbox_path):
        # Create permissive profile
        with open(os.path.join(sandbox_path, 'permissive.sb'), 'w') as f:
            f.write('(version 1)\n(allow default)\n')
        print("  Created permissive sandbox profile")

    # 3. Modify launchd to skip SEP checks
    launchd_plist = os.path.join(rootfs_path, 'System/Library/LaunchDaemons/com.apple.launchd.plist')
    if os.path.exists(launchd_plist):
        with open(launchd_plist, 'rb') as f:
            plist = plistlib.load(f)
        if 'EnvironmentVariables' not in plist:
            plist['EnvironmentVariables'] = {}
        plist['EnvironmentVariables']['AMFI_ALLOW_ANY_SIGNATURE'] = '1'
        plist['EnvironmentVariables']['SANDBOX_ALLOW_ALL'] = '1'
        with open(launchd_plist, 'wb') as f:
            plistlib.dump(plist, f)
        print("  Added permissive environment variables")

    # 4. Create minimal /etc/rc.local for early boot
    rc_local = os.path.join(rootfs_path, 'etc/rc.local')
    os.makedirs(os.path.dirname(rc_local), exist_ok=True)
    with open(rc_local, 'w') as f:
        f.write('#!/bin/sh\n')
        f.write('# Early boot script for a80 iOS port\n')
        f.write('mount -t devfs devfs /dev\n')
        f.write('mount -t procfs procfs /proc\n')
        f.write('sysctl -w kern.securelevel=0\n')
        f.write('exit 0\n')
    os.chmod(rc_local, 0o755)
    print("  Created /etc/rc.local")

    # 5. Remove/disable problematic launch daemons
    disabled_daemons = [
        'com.apple.mobile.softwareupdated.plist',
        'com.apple.iotkitd.plist',
        'com.apple.secutilsd.plist',
        'com.apple.trustd.plist',
    ]
    launchd_dir = os.path.join(rootfs_path, 'System/Library/LaunchDaemons')
    for daemon in disabled_daemons:
        path = os.path.join(launchd_dir, daemon)
        if os.path.exists(path):
            os.rename(path, path + '.disabled')
            print(f"  Disabled {daemon}")

    # 6. Create device-specific fstab
    fstab = os.path.join(rootfs_path, 'etc/fstab')
    with open(fstab, 'w') as f:
        f.write('# a80 iOS fstab\n')
        f.write('/dev/root / hfs rw 0 1\n')
        f.write('devfs /dev devfs rw 0 0\n')
        f.write('procfs /proc procfs rw 0 0\n')
    print("  Created /etc/fstab")

    # 7. Patch dyld shared cache for arm64e -> arm64 if needed
    # (Not needed for iPhone X which is arm64)

    print("Rootfs tweaks complete")

if __name__ == '__main__':
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <rootfs_path>")
        sys.exit(1)
    tweak_rootfs(sys.argv[1])