import sys, os
sys.path.insert(0, os.path.dirname(__file__))
from test_core import run_uart_test

ECHO = "COM4"
TEST = "COM5"

for n in (1, 2, 3):
    out = run_uart_test(ECHO, TEST, n)
    result = "PASS" if "TEST: PASS" in out else "FAIL"
    print("UART{}: {}".format(n, result))