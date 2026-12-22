# SPDX-License-Identifier: AGPL-3.0-only
"""Start a private Orca runtime; never launch vendor slicer GUIs."""
import concurrent.futures
import json
import os
from pathlib import Path
import re
import subprocess

BASE = Path(__file__).resolve().parent
HOME = Path.home()


def inspect(key, mode, location):
    if not location.exists():
        return '未找到组件'
    try:
        out = subprocess.run(['bash', str(BASE/'check.sh'), mode, str(location)],
                             capture_output=True, timeout=90, check=True)
        item = json.loads(out.stdout)[key]
        flag = 'initialized' if key == 'flash' else 'healthy'
        if item.get(flag) is True and re.fullmatch(r'[0-9.]{1,24}', item['version']):
            return '组件就绪 · ' + item['version']
    except (OSError, subprocess.SubprocessError, KeyError, ValueError, TypeError, AttributeError):
        pass
    return '组件检查失败'


def main():
    runtime = BASE.parent
    target = runtime/'resources/web/homepage/js/multicloud.js'
    binary = runtime/'bin/orca-slicer'
    if not binary.is_file():
        raise SystemExit('Install into a private runtime first')
    specs = [('flash','flash',HOME/'AppImages/flash-studio-1.7.9/bin'),
             ('snap','snap-image',HOME/'AppImages/snapmaker_orca.appimage')]
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        checks = {key:pool.submit(inspect,key,mode,path) for key,mode,path in specs}
    lines = [f'document.getElementById("mc-{key}").textContent={json.dumps(f.result())};'
             for key,f in checks.items()]
    temp = target.with_suffix(f'.{os.getpid()}.tmp')
    temp.write_text('\n'.join(lines), encoding='ascii')
    temp.replace(target)
    data = HOME/'.config/OrcaSlicer-MultiCloud'
    data.mkdir(mode=0o700, exist_ok=True)
    os.environ.setdefault('GDK_SCALE','2')
    os.chdir(runtime)
    os.execv(binary,[str(binary),'--datadir',str(data)])


if __name__ == '__main__':
    main()
