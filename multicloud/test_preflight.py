import tempfile
import unittest
from pathlib import Path
import preflight

class LayoutTest(unittest.TestCase):
    def test_windows_requires_web(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for f in ['FlashNetwork.dll','resources/data/FLASHNETWORK9.DAT','resources/snapmaker_control_windows_x64.exe']:
                (root/f).parent.mkdir(parents=True, exist_ok=True)
                (root/f).write_bytes(b'x')
            self.assertEqual(preflight.missing('windows',root,root), ['snap.web'])
    def test_empty_install(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(len(preflight.missing('linux',Path(tmp),Path(tmp))),4)
