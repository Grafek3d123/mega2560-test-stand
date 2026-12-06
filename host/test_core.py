import subprocess
import sys
import time

import serial

__test__ = False  # prevent pytest from collecting test_one as a test

UART_CMDS = {
    1: ("u", "t"),
    2: ("2", "y"),
    3: ("3", "z"),
}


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


def run_board_test(port, hexfile, baud, no_flash):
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


def run_uart_test(echo_port, test_port, uart_num, baud=115200, settle=3.0):
    """Loopback test between two boards.

    The echo board repeats whatever it receives on the given UART, while the
    test board sends "PING" and expects the echo back. Returns the raw UART
    output of the test board (contains "TEST: PASS"/"TEST: FAIL").
    """
    if uart_num not in UART_CMDS:
        raise ValueError("Unsupported UART: {}".format(uart_num))
    echo_cmd, test_cmd = UART_CMDS[uart_num]

    # Enable echo mode on the echo board.
    s = serial.Serial(echo_port, baud, timeout=0.5, dsrdtr=False, rtscts=False)
    s.dtr = True
    s.rts = True
    time.sleep(settle)
    s.write(echo_cmd.encode())
    time.sleep(0.5)
    s.close()

    time.sleep(1)

    # Run the loopback test on the test board.
    s = serial.Serial(test_port, baud, timeout=0.5, dsrdtr=False, rtscts=False)
    s.dtr = True
    s.rts = True
    time.sleep(settle)
    s.write(test_cmd.encode())
    time.sleep(1)
    buf = ""
    end = time.time() + 3
    while time.time() < end:
        c = s.read(256)
        if c:
            buf += c.decode("utf-8", errors="replace")
        time.sleep(0.1)
    s.close()
    return buf