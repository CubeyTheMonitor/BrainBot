#!/bin/sh
set -eu
apt-get update
apt-get install -y --no-install-recommends qemu-system-x86 qemu-system-gui qemu-utils
