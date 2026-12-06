import io
import json
import os
import sys
import tempfile
import unittest
from unittest.mock import patch, MagicMock

sys.path.insert(0, os.path.dirname(__file__))

from board_profiles import get_profile
from test_core import flash, run_selftest, run_uart_test, run_board_test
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

    def test_empty(self):
        with patch("test_stand.list_ports.comports", return_value=[]):
            self.assertEqual(ports_now(), set())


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

    def test_append(self):
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "out.jsonl")
            log_result(path, "json", "COM3", "PASS", "")
            log_result(path, "json", "COM4", "FAIL", "err")
            with open(path) as f:
                lines = f.read().splitlines()
            self.assertEqual(len(lines), 2)


class TestFlash(unittest.TestCase):
    @patch("test_core.subprocess.run")
    def test_success(self, mock_run):
        mock_run.return_value = MagicMock(returncode=0, stdout="ok", stderr="")
        ok, log = flash("COM3", "test.hex")
        self.assertTrue(ok)

    @patch("test_core.subprocess.run")
    def test_failure(self, mock_run):
        mock_run.return_value = MagicMock(returncode=1, stdout="", stderr="err")
        ok, log = flash("COM3", "test.hex")
        self.assertFalse(ok)
        self.assertIn("err", log)


class TestRunSelftest(unittest.TestCase):
    @patch("test_core.serial.Serial")
    def test_returns_buf(self, mock_serial):
        instance = MagicMock()
        instance.read.side_effect = lambda size: b"hello" if not hasattr(instance, "_done") else b""
        # simpler: return hello once then empty
        calls = {"n": 0}
        def _read(size):
            if calls["n"] == 0:
                calls["n"] += 1
                return b"hello"
            return b""
        instance.read.side_effect = _read
        mock_serial.return_value = instance
        # make time.sleep no-op
        with patch("test_core.time.sleep"):
            out = run_selftest("COM3", settle=0, timeout=0.1)
        self.assertIn("hello", out)


class TestTestOne(unittest.TestCase):
    @patch("test_core.run_selftest", return_value="--- SELFTEST: PASS ---")
    @patch("test_core.flash", return_value=(True, "ok"))
    def test_pass(self, mock_flash, mock_st):
        r, d = run_board_test("COM3", "test.hex", 115200, False)
        self.assertEqual(r, "PASS")

    @patch("test_core.run_selftest", return_value="--- SELFTEST: FAIL ---")
    @patch("test_core.flash", return_value=(True, "ok"))
    def test_fail(self, mock_flash, mock_st):
        r, d = run_board_test("COM3", "test.hex", 115200, False)
        self.assertEqual(r, "FAIL")

    @patch("test_core.flash", return_value=(False, "err"))
    def test_flash_fail(self, mock_flash):
        r, d = run_board_test("COM3", "test.hex", 115200, False)
        self.assertEqual(r, "FLASH_FAIL")

    @patch("test_core.run_selftest", return_value="garbage")
    @patch("test_core.flash", return_value=(True, "ok"))
    def test_unknown(self, mock_flash, mock_st):
        r, d = run_board_test("COM3", "test.hex", 115200, False)
        self.assertEqual(r, "UNKNOWN")

    @patch("test_core.run_selftest", return_value="--- SELFTEST: PASS ---")
    def test_no_flash(self, mock_st):
        r, d = run_board_test("COM3", "test.hex", 115200, True)
        self.assertEqual(r, "PASS")


class TestUartTest(unittest.TestCase):
    def test_invalid_uart(self):
        with self.assertRaises(ValueError):
            run_uart_test("COM3", "COM4", 99)


if __name__ == "__main__":
    unittest.main()