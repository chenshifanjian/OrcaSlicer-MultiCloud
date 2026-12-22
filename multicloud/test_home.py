import unittest
from pathlib import Path

class Home(unittest.TestCase):
    def test_native_and_new_sections(self):
        html = (Path(__file__).resolve().parents[1]/'resources/web/homepage/index.html').read_text()
        for item in ['BambuCloudSection','mc-flash','mc-snap','multicloud.js']:
            self.assertEqual(html.count(item),1,item)
