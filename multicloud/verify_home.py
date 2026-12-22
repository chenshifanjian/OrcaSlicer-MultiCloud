# SPDX-License-Identifier: AGPL-3.0-only
"""Offline rendering check for a prepared runtime, with no printer access."""
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright

if __name__ == '__main__':
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path='/usr/bin/chromium',headless=True)
        page = browser.new_page(offline=True)
        page.goto((Path(sys.argv[1]).resolve()/'resources/web/homepage/index.html').as_uri())
        # Exercise the host's sidebar presentation hook without account data.
        page.evaluate('SetLoginPanelVisibility(true)')
        for key in ('mc-flash','mc-snap'):
            element = page.locator('#'+key)
            assert element.is_visible() and '组件就绪' in element.inner_text(), key
            print(key,element.inner_text())
        browser.close()
