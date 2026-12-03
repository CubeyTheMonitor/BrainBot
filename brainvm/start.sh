#!/bin/sh
cd "$(dirname "$0")" || exit 1
if ! command -v qemu-system-i386 >/dev/null || ! command -v qemu-img >/dev/null; then
    echo "Install QEMU first: sudo sh install.sh"
    exit 1
fi
exec ./brainvm "$@"
