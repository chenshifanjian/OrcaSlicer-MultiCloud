import unittest
import probe

class ProbeTest(unittest.TestCase):
    def test_only_framed_valid_port(self):
        self.assertEqual(probe.port(b"PORT:12345\r\n\r\n"),12345)
        for x in (b"PORT:65536",b"PORT:0",b"xPORT:123",b"PORT:-1"):
            self.assertIsNone(probe.port(x+b"\r\n\r\n"))
    def test_reject_partial_health(self):
        self.assertFalse(probe.healthy({"status":"ok"},12345))
    def test_reject_other_host(self):
        self.assertFalse(probe.healthy({"status":"ok","components":{"ipc_server":"ok","web_server":"ok"},"server_url":{"base_url":"http://example.org:12345"}},12345))
    def test_version_gate(self):
        self.assertFalse(probe.compatible("4.0.0",[]))
        self.assertFalse(probe.compatible("3.0.0",["unknown"]))
        self.assertFalse(probe.compatible("3.0.0",[]))
        self.assertTrue(probe.compatible("3.4.0",[]))
        self.assertFalse(probe.compatible("3.4.0",["missing"]))
