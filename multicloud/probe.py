# SPDX-License-Identifier: AGPL-3.0-only
"""Offline, Linux-only compatibility check. Run with check.sh."""
import ctypes
import http.client
import json
import re
import subprocess
import sys
import time


def port(data):
    match = re.search(rb'(?m)^PORT:([0-9]{1,5})\r\n\r\n', data)
    if match and 0 < int(match[1]) <= 65535:
        return int(match[1])


def healthy(body, number):
    if not isinstance(body, dict):
        return False
    services = body.get('components')
    urls = body.get('server_url')
    return ((body.get('status') == 'ok' or body.get('ok') is True)
            and isinstance(services, dict) and isinstance(urls, dict)
            and all(services.get(k) == 'ok' for k in ('ipc_server', 'web_server'))
            and urls.get('base_url') in (f'http://127.0.0.1:{number}', f'http://127.0.0.1:{number}/'))


def compatible(version, missing):
    return version == '3.4.0' and not missing


def flash():
    lib = ctypes.CDLL('/vendor/libFlashNetwork.so')
    names = open('/app/exports.txt', encoding='ascii').read().split()
    missing = [name for name in names if not hasattr(lib, name)]
    version = None
    if 'fnet_getVersion' not in missing:
        lib.fnet_getVersion.restype = ctypes.c_char_p
        lib.fnet_getVersion.argtypes = []
        version = (lib.fnet_getVersion() or b'').decode('ascii')
    matched = compatible(version, missing) and len(names) == 119
    host = None
    initialized = False
    if matched:
        class LogSettings(ctypes.Structure):
            _fields_ = [('fileDir', ctypes.c_char_p), ('expireHours', ctypes.c_int),
                        ('level', ctypes.c_int)]
        settings = LogSettings(b'/home', 1, 0)
        lib.fnet_initlize.argtypes = [ctypes.c_char_p, ctypes.POINTER(LogSettings)]
        lib.fnet_initlize.restype = ctypes.c_int
        lib.fnet_uninitlize.argtypes = []
        lib.fnet_uninitlize.restype = None
        initialized = lib.fnet_initlize(b'/settings.dat', ctypes.byref(settings)) == 0
        if initialized:
            try:
                from urllib.parse import urlsplit
                lib.fnet_getHomePageUrl.argtypes = []
                lib.fnet_getHomePageUrl.restype = ctypes.c_char_p
                host = urlsplit((lib.fnet_getHomePageUrl() or b'').decode()).hostname
            finally:
                lib.fnet_uninitlize()
    return dict(version=version, checked=len(names), missing=missing,
                matches_source=matched, initialized=initialized, home_host=host if initialized else None)


def snap(resources='/vendor', on_ready=None):
    proc = subprocess.Popen([str(resources)+'/snapmaker_control_linux_x64', '--locale=zh_CN', '--orca'],
                            cwd=resources, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    try:
        import select
        import os
        assert proc.stdout is not None
        data = b''
        end = time.monotonic() + 8
        while time.monotonic() < end and len(data) < 65536:
            if not select.select([proc.stdout], [], [], .25)[0]:
                continue
            block = os.read(proc.stdout.fileno(), 4096)
            if not block:
                break
            data += block
            number = port(data)
            if number:
                break
        else:
            return {'error':'no port within limits'}
        number = port(data)
        if not number:
            return {'error':'no valid port'}
        for _ in range(20):
            body = {}
            ready = False
            conn = http.client.HTTPConnection('127.0.0.1', number, timeout=.5)
            try:
                conn.request('GET','/api/health')
                response = conn.getresponse()
                body = json.loads(response.read(65536))
                ready = response.status == 200 and healthy(body, number)
            except (OSError, ValueError, http.client.HTTPException):
                pass
            finally:
                conn.close()
            # Retry only health checks, never a user-facing authorization window.
            if ready:
                if on_ready:
                    return on_ready(number, body['server_url'])
                return dict(healthy=True, version=body.get('cli_version'), pages=sorted(body['server_url']))
            time.sleep(.15)
        return dict(healthy=False)
    finally:
        proc.terminate()
        try:
            proc.wait(2)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()


if __name__ == '__main__':
    name = sys.argv[1]
    result = {'flash':flash, 'snap':snap}[name]()
    print(json.dumps({name:result}))
    sys.exit(0 if result.get('healthy') or result.get('initialized') else 1)
