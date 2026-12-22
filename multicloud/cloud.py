# SPDX-License-Identifier: AGPL-3.0-only
from urllib.parse import urlsplit


def gateway_page(port, path):
    if (not 0 < port <= 65535 or not isinstance(path,str) or not path.startswith('/')
            or path.startswith('//') or '\\' in path or any(ord(c)<32 for c in path)):
        raise ValueError('Invalid Gateway page')
    return f'http://127.0.0.1:{port}{path}'


def vendor_origin(url):
    parts = urlsplit(url)
    if parts.scheme == 'https' and parts.netloc in ('desktop.voxelshare.com',):
        return 'https://' + parts.netloc
