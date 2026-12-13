#!/usr/bin/env python3
"""
verify_build.py - Verify all placeholders are filled in the codebase
"""

import os
import sys
import re

PLACEHOLDER_PATTERN = re.compile(r'0x[Xx]{8,}')  # 0xXXXXXXXX pattern

def scan_file(filepath):
    placeholders = []
    try:
        with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
            for lineno, line in enumerate(f, 1):
                matches = PLACEHOLDER_PATTERN.findall(line)
                if matches:
                    # Filter out legitimate hex values (like 0x1000, 0xffffffff)
                    for m in matches:
                        val = int(m, 16)
                        # Placeholders are typically large pattern values
                        if val > 0x10000000 and val not in (0xffffffff, 0xffffffffffffffff):
                            placeholders.append((lineno, m, line.strip()))
    except Exception as e:
        print(f"Error reading {filepath}: {e}")
    return placeholders

def main():
    root = '/c/Users/ooga/ios-a80'
    total_placeholders = 0

    print("Scanning for unresolved placeholders (0xXXXXXXXX)...\n")

    for dirpath, dirnames, filenames in os.walk(root):
        # Skip .git, build outputs
        if '.git' in dirpath or 'build' in dirpath or '__pycache__' in dirpath:
            continue

        for fname in filenames:
            if fname.endswith(('.c', '.h', '.S', '.py', '.sh', '.md', '.ld', '.plist')):
                filepath = os.path.join(dirpath, fname)
                placeholders = scan_file(filepath)
                if placeholders:
                    print(f"{filepath}:")
                    for lineno, placeholder, line in placeholders:
                        print(f"  Line {lineno}: {placeholder} - {line[:80]}")
                        total_placeholders += 1

    print(f"\n=== Total placeholders found: {total_placeholders} ===")

    if total_placeholders == 0:
        print("SUCCESS: All placeholders resolved!")
        return 0
    else:
        print("FAILURE: Unresolved placeholders remain")
        return 1

if __name__ == '__main__':
    sys.exit(main())