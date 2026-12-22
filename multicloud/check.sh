#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
set -euo pipefail
[[ $# == 2 ]] || exit 2
mode=$1
vendor=$(realpath -e -- "$2")
cd "$(dirname "$0")"
extra=()
case $mode in
 flash)
    test -f "$vendor/libFlashNetwork.so"
    extra=(--ro-bind "$vendor/../resources/data/FLASHNETWORK9.DAT" /settings.dat) ;;
 snap-pages|snap-image)
    # Only run this on a trusted, official AppImage.
    tmp=$(mktemp -d "${TMPDIR:-$HOME/.cache}/orca-sm.XXXXXXXX")
    trap 'rm -rf -- "$tmp"' EXIT
    offset=$(timeout 5 "$vendor" --appimage-offset)
    [[ $offset =~ ^[0-9]+$ ]] || exit 2
    timeout 45 unsquashfs -no-progress -q -offset "$offset" -d "$tmp/root" "$vendor" resources/snapmaker_control_linux_x64 resources/web/flutter_web
    vendor="$tmp/root/resources"
    if [[ $mode == snap-image ]]; then mode=snap; fi ;;
 snap) test -x "$vendor/snapmaker_control_linux_x64" ;;
 *) exit 2 ;;
esac
script=probe.py
if [[ $mode == snap-pages ]]; then script=snap_pages.py; fi
timeout 30 bwrap --die-with-parent --unshare-all --new-session --clearenv \
 --ro-bind /usr /usr --symlink usr/lib /lib64 --symlink usr/lib /lib --symlink usr/bin /bin \
 --dev /dev --proc /proc --tmpfs /home --tmpfs /tmp --setenv HOME /home --setenv PATH /usr/bin \
 --ro-bind "$PWD/probe.py" /app/probe.py --ro-bind "$PWD/exports.txt" /app/exports.txt \
 --ro-bind "$PWD/cloud.py" /app/cloud.py --ro-bind "$PWD/snap_pages.py" /app/snap_pages.py \
 --ro-bind "$vendor" /vendor "${extra[@]}" --chdir /home /usr/bin/python3 -B /app/"$script" "$mode"
