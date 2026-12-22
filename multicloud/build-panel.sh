#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")"
: "${1:?Flashforge 1.7.9 FlashNetworkIntfc source directory}" "${2:?private runtime root}"
mkdir -p "$2/multicloud"
g++ -std=c++17 -include cstring -include cstdio -I"$1" flash_cloud.cpp "$1/FlashNetworkIntfc.cpp" -o "$2/multicloud/flash-cloud" $(pkg-config --cflags --libs gtk+-3.0) -ldl
cp cloud_panel.py cloud.py snap_pages.py probe.py launch.py "$2/multicloud/"
