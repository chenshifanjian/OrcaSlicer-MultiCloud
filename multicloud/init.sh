#!/bin/bash
set -eu
cd "$(dirname "$0")"
bin=$(mktemp "${TMPDIR:?}/flash-check.XXXXXXXX")
trap 'rm -f "$bin"' EXIT
g++ -std=c++17 -include cstring -include cstdio -I"$1" flash_init.cpp "$1/FlashNetworkIntfc.cpp" -ldl -o "$bin"
timeout 15 bwrap --die-with-parent --unshare-all --new-session --clearenv \
 --ro-bind /usr /usr --symlink usr/lib /lib64 --symlink usr/lib /lib \
 --dev /dev --proc /proc --tmpfs /home --tmpfs /tmp --setenv HOME /home \
 --ro-bind "$bin" /probe --ro-bind "$2" /vendor --chdir /home /probe
