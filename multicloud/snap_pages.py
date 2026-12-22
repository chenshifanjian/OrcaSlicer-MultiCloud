# SPDX-License-Identifier: AGPL-3.0-only
import http.client
from urllib.parse import urlsplit, urljoin
from cloud import gateway_page
from probe import snap


def pages(number, routes):
    urls = {}
    for key in ('home_page', 'device_control', 'pre_paint_upload_page'):
        url = gateway_page(number, routes[key])
        loc = urlsplit(url)
        conn = http.client.HTTPConnection('127.0.0.1',number,timeout=4)
        try:
            for _ in range(4):
                conn.request('GET', (loc.path or '/') + ('?' + loc.query if loc.query else ''))
                response = conn.getresponse()
                if response.status not in (301,302,303,307,308):
                    break
                url = urljoin(url, response.getheader('Location',''))
                loc = urlsplit(url)
                if loc.scheme != 'http' or loc.netloc != f'127.0.0.1:{number}':
                    raise RuntimeError('External redirect rejected')
                conn.close()
            else:
                raise RuntimeError('Too many local redirects')
            if response.status != 200 or 'html' not in response.getheader('Content-Type',''):
                raise RuntimeError('Gateway page unavailable: '+key+' '+str(response.status))
            if b'<html' not in response.read(65536).lower():
                raise RuntimeError('Expected a web document')
            urls[key] = url
        finally:
            conn.close()
    return urls


if __name__ == '__main__':
    result = snap(on_ready=pages)
    if 'home_page' not in result:
        raise SystemExit('Gateway not ready')
    print('Verified local HTML:', ', '.join(result))
