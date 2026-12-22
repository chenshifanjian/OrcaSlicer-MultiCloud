# SPDX-License-Identifier: AGPL-3.0-only
"""Read-only layout check. No library loading, account access or networking."""
import argparse
import json
import sys
from pathlib import Path


def missing(target, flash, snap):
    dll, cli = {'windows': ('FlashNetwork.dll','snapmaker_control_windows_x64.exe'),
                'linux': ('bin/libFlashNetwork.so','snapmaker_control_linux_x64')}[target]
    files = {'flash.sdk': flash / dll,
             'flash.data': flash / 'resources/data/FLASHNETWORK9.DAT',
             'snap.cli': snap / 'resources' / cli,
             'snap.web': snap / 'resources/web/flutter_web/index.html'}
    return [key for key, path in files.items() if not path.is_file() or not path.stat().st_size]


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('flash',type=Path)
    parser.add_argument('snap',type=Path)
    parser.add_argument('--target',choices=['linux','windows'],default={'linux':'linux','win32':'windows'}.get(sys.platform))
    args = parser.parse_args()
    if not args.target:
        parser.error('Specify --target linux or windows')
    try:
        absent = missing(args.target,args.flash,args.snap)
    except OSError:
        parser.error('File check failed; verify permissions')
    print(json.dumps(dict(platform=args.target,missing=absent,check='files-only')))
    sys.exit(int(bool(absent)))
