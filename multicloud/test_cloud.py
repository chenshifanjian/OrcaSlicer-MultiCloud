import unittest
from cloud import gateway_page, vendor_origin

class CloudTest(unittest.TestCase):
    def test_local_pages(self):
        for path in ('//elsewhere','https://example.org','/\\evil','/a\n',''):
            with self.assertRaises(ValueError):
                gateway_page(2345,path)
        self.assertEqual(gateway_page(2345,'/#/home'),'http://127.0.0.1:2345/#/home')
    def test_reject_foreign_origin(self):
        for u in ['https://example.org','http://flashforge.com','https://flashforge.com.other','https://user@flashforge.com']:
            self.assertIsNone(vendor_origin(u))
