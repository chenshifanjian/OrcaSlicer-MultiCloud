#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
set -eu
cd "$(dirname "$0")"
case "$1" in
 flash) test -f "$2/libFlashNetwork.so" ;;
 snap) test -x "$2/snapmaker_control_linux_x64" ;;
 *) exit 2 ;;
esac
exec timeout 30 bwrap --die-with-parent --unshare-all --new-session --clearenv \
 --ro-bind /usr /usr --symlink usr/lib /lib64 --symlink usr/lib /lib --symlink usr/bin /bin \
 --dev /dev --proc /proc --tmpfs /home --tmpfs /tmp --setenv HOME /home --setenv PATH /usr/bin \
 --ro-bind "$PWD" /app --ro-bind "$2" /vendor --chdir /home /usr/bin/python3 -IB /app/probe.py "$1"
