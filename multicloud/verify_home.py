# SPDX-License-Identifier: AGPL-3.0-only
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright

if __name__ == '__main__':
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path='/usr/bin/chromium', headless=True)
        page = browser.new_page(offline=True)
        page.goto((Path(sys.argv[1]).resolve()/'resources/web/homepage/index.html').as_uri())
        page.evaluate('SetLoginPanelVisibility(true)')
        assert page.locator('#BtnArea').is_visible()
        assert page.locator('#multi-cloud, #mc-flash, #mc-snap').count() == 0
        assert '组件就绪' not in page.locator('#LeftBoard').inner_text()
        for active in ([], ['flashforge'], ['snapmaker'], ['flashforge','snapmaker'], []):
            page.evaluate("ids => HandleStudio({command:'cloud_providers_info',data:{providers:['orca',...ids]}})",active)
            for name in ('Flashforge','Snapmaker'):
                assert page.locator('#FlashforgeDevices' if name=='Flashforge' else '#SnapmakerCloud').is_visible() == (name.lower() in active)
        print('Normal navigation; no cards; both provider switches independent')
        page.evaluate("HandleStudio({command:'cloud_providers_info',data:{providers:['orca','snapmaker']}});window.sent=[];window.SendWXMessage=s=>sent.push(JSON.parse(s).command);true")
        page.locator('#SnapmakerCloud').click(timeout=1500)
        assert page.evaluate("sent.pop()") == 'multicloud_snap_devices'
        page.evaluate('SetSnapMode(true)')
        assert page.locator('body.cloud-mode #SnapmakerCloud[aria-pressed=true]').is_visible()
        page.locator('[menu=recent]').first.click(timeout=1500)
        assert page.evaluate("sent.includes('homepage_close_cloud') && !m_CloudMode")
        print('Snapmaker devices open in home layout; Recent restores navigation')
        page.evaluate("HandleStudio({command:'cloud_providers_info',data:{providers:['orca','flashforge']}})")
        page.locator('#FlashforgeDevices').click(timeout=1500)
        assert page.evaluate('sent.pop()')=='multicloud_flash_devices'
        page.evaluate('SetFlashMode(true)')
        assert page.locator('body.cloud-mode #FlashforgeDevices[aria-pressed=true]').is_visible()
        page.locator('[menu=recent]').first.click(timeout=1500)
        assert page.evaluate('!m_CloudMode')
        print('Flashforge embedded navigation and return passed')
        browser.close()
