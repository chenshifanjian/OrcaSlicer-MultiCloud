import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

class Home(unittest.TestCase):
    def test_quiet_start(self):
        html = (ROOT/'resources/web/homepage/index.html').read_text(encoding='utf8')
        self.assertIn('BambuCloudSection', html)
        for item in ['AD5X', '· U1', 'mc-flash', 'mc-snap', 'multicloud.js']:
            self.assertNotIn(item, html, item)
        launcher = (ROOT/'multicloud/launch.py').read_text(encoding='utf8')
        self.assertNotIn('check.sh', launcher)
        self.assertIn('zh_CN', launcher)

    def test_native_preferences(self):
        gui = ROOT/'src/slic3r/GUI'
        source = (gui/'Preferences.cpp').read_text(encoding='utf8')
        for brand in ['Bambu','Flashforge','Snapmaker']:
            self.assertIn('Enable '+brand+' Cloud',source,brand)
        self.assertIn('language = "zh_CN";', (gui/'GUI_App.cpp').read_text(encoding='utf8'))
