import subprocess
import sys
import time

import serial


def flash(port, hexfile, baud=115200):
    cmd = ["avrdude", "-c", "wiring", "-p", "m2560", "-P", port, "-b", str(baud),
           "-D", "-U", "flash:w:{}:i".format(hexfile)]
    r = subprocess.run(cmd, capture_output=True, text=True)
    out = (r.stdout + "\n" + r.stderr).strip()
    if r.returncode != 0:
        print(r.stdout)
        print(r.stderr, file=sys.stderr)
        return False, out
    return True, out


def run_selftest(port, baud=115200, settle=2.0, timeout=10.0):
    s = serial.Serial(port, baud, timeout=0.5, dsrdtr=False, rtscts=False)
    s.dtr = True
    s.rts = True
    time.sleep(settle)
    s.write(b"s\n")
    time.sleep(0.5)
    buf = ""
    end = time.time() + timeout
    while time.time() < end:
        chunk = s.read(256)
        if chunk:
            buf += chunk.decode("utf-8", errors="replace")
        time.sleep(0.1)
    s.close()
    return buf


def test_one(port, hexfile, baud, no_flash):
    if not no_flash:
        ok, log = flash(port, hexfile, baud)
        if not ok:
            return "FLASH_FAIL", log
    out = run_selftest(port, baud)
    if "SELFTEST: PASS" in out:
        return "PASS", ""
    if "SELFTEST: FAIL" in out:
        return "FAIL", out.strip().replace("\n", " | ")
    return "UNKNOWN", out.strip().replace("\n", " | ")[:200]