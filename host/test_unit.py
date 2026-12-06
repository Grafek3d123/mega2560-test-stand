import io
import json
import os
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, os.path.dirname(__file__))

from board_profiles import get_profile
from test_core import run_uart_test
from test_stand import ports_now, log_result


class TestBoardProfiles(unittest.TestCase):
    def test_valid_profile(self):
        p = get_profile("atmega2560")
        self.assertEqual(p["mcu"], "atmega2560")
        self.assertEqual(p["vid"], 0x2341)

    def test_invalid_profile(self):
        with self.assertRaises(ValueError):
            get_profile("unknown")


class TestPortsNow(unittest.TestCase):
    class FakePort:
        def __init__(self, device, vid, pid):
            self.device = device
            self.vid = vid
            self.pid = pid

    def test_filter(self):
        fake = [
            self.FakePort("COM3", 0x2341, 0x0042),
            self.FakePort("COM4", 0x1234, 0x5678),
        ]
        with patch("test_stand.list_ports.comports", return_value=fake):
            self.assertEqual(ports_now(0x2341, 0x0042), {"COM3"})
            self.assertEqual(ports_now(), {"COM3", "COM4"})


class TestLogResult(unittest.TestCase):
    def test_json(self):
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "out.jsonl")
            log_result(path, "json", "COM3", "PASS", "")
            with open(path) as f:
                obj = json.loads(f.readline())
            self.assertEqual(obj["port"], "COM3")
            self.assertEqual(obj["result"], "PASS")

    def test_csv(self):
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "out.csv")
            log_result(path, "csv", "COM3", "PASS", "")
            with open(path) as f:
                lines = f.read().splitlines()
            self.assertEqual(lines[0], "timestamp,port,result,detail")
            self.assertTrue(lines[1].endswith("COM3,PASS,"))


class TestUartTest(unittest.TestCase):
    def test_invalid_uart(self):
        with self.assertRaises(ValueError):
            run_uart_test("COM3", "COM4", 99)


if __name__ == "__main__":
    unittest.main()