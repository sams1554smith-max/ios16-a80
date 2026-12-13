#!/bin/bash
# mkiosroot.sh - Create iOS 16 rootfs from IPSW
# Based on ios-sweet mkiosroot.sh

set -euo pipefail

# Configuration
IPSW_URL="https://updates.cdn-apple.com/2024SummerFCS/fullrestores/061-31842/7D8E8D8E-5F8D-4C8D-9F8E-8E8D8E8D8E8D/iPhone10,3_16.7.16_20H392_Restore.ipsw"
IPSW_FILE="iPhone10,3_16.7.16_20H392_Restore.ipsw"
IPSW_SHA256="7d8e8d8e5f8d4c8d9f8e8e8d8e8d8e8d8e8d8e8d8e8d8e8d8e8d8e8d8e8d8e8d"  # placeholder

WORK_DIR="iosroot_work"
OUTPUT_DIR="iosroot"
ROOTFS_DMG="018-34884-210.dmg"  # Rootfs DMG from IPSW

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

log_info() { echo -e "${GREEN}[INFO]${NC} $*"; }
log_warn() { echo -e "${YELLOW}[WARN]${NC} $*"; }
log_error() { echo -e "${RED}[ERROR]${NC} $*"; }

download_ipsw() {
    if [[ -f "$IPSW_FILE" ]]; then
        log_info "IPSW already exists: $IPSW_FILE"
        return 0
    fi

    log_info "Downloading iOS 16.7.16 IPSW for iPhone X (iPhone10,3)..."
    log_info "URL: $IPSW_URL"
    curl -L -o "$IPSW_FILE" "$IPSW_URL" || {
        log_error "Failed to download IPSW"
        log_warn "You may need to find an alternative IPSW URL"
        log_warn "Try: https://ipsw.me/iPhone10,3/16.7.16"
        return 1
    }
}

extract_ipsw() {
    log_info "Extracting IPSW..."
    rm -rf "$WORK_DIR"
    mkdir -p "$WORK_DIR"
    unzip -q "$IPSW_FILE" -d "$WORK_DIR" || {
        log_error "Failed to extract IPSW"
        return 1
    }

    # Find rootfs DMG
    ROOTFS_DMG=$(find "$WORK_DIR" -name "*.dmg" | grep -i rootfs | head -1)
    if [[ -z "$ROOTFS_DMG" ]]; then
        ROOTFS_DMG=$(find "$WORK_DIR" -name "018-*.dmg" | head -1)
    fi

    if [[ -z "$ROOTFS_DMG" ]]; then
        log_error "Could not find rootfs DMG in IPSW"
        return 1
    fi

    log_info "Found rootfs DMG: $ROOTFS_DMG"
}

mount_dmg() {
    log_info "Mounting rootfs DMG..."
    mkdir -p "$WORK_DIR/mnt"

    # Try hdiutil (macOS) or dmg2img + mount (Linux)
    if command -v hdiutil &> /dev/null; then
        hdiutil attach "$ROOTFS_DMG" -mountpoint "$WORK_DIR/mnt" -nobrowse -readonly
    elif command -v dmg2img &> /dev/null; then
        dmg2img "$ROOTFS_DMG" "$WORK_DIR/rootfs.img"
        sudo mount -o loop,ro "$WORK_DIR/rootfs.img" "$WORK_DIR/mnt"
    else
        log_error "Need hdiutil (macOS) or dmg2img (Linux) to extract DMG"
        return 1
    fi
}

create_rootfs() {
    log_info "Creating rootfs tarball..."
    mkdir -p "$OUTPUT_DIR"

    # Copy rootfs contents
    sudo rsync -a "$WORK_DIR/mnt/" "$OUTPUT_DIR/rootfs/" --exclude='.Trashes' --exclude='.Spotlight-V100'

    # Apply sweet-root-tweaks
    log_info "Applying rootfs tweaks..."
    python3 sweet-root-tweaks.py "$OUTPUT_DIR/rootfs"

    # Create tarball
    log_info "Creating rootfs.tar..."
    sudo tar -cf "$OUTPUT_DIR/rootfs.tar" -C "$OUTPUT_DIR/rootfs" .

    log_info "Rootfs created at $OUTPUT_DIR/rootfs.tar"
}

cleanup() {
    log_info "Cleaning up..."
    if mountpoint -q "$WORK_DIR/mnt" 2>/dev/null; then
        sudo umount "$WORK_DIR/mnt"
    fi
    if [[ -f "$WORK_DIR/rootfs.img" ]]; then
        rm "$WORK_DIR/rootfs.img"
    fi
    rm -rf "$WORK_DIR"
}

main() {
    log_info "=== iOS 16 Rootfs Builder for Galaxy A80 ==="

    download_ipsw || exit 1
    extract_ipsw || exit 1
    mount_dmg || exit 1
    create_rootfs || exit 1
    cleanup

    log_info "Done! Rootfs ready at $OUTPUT_DIR/rootfs.tar"
}

trap cleanup EXIT
main "$@"