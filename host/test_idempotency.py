import argparse
import os
import sys
import time

sys.path.insert(0, os.path.dirname(__file__))
from test_core import test_one


def main():
    ap = argparse.ArgumentParser(description="Idempotency check: flash + test twice")
    ap.add_argument("port")
    ap.add_argument("--hex", default="firmware/mega_test.hex")
    ap.add_argument("--baud", type=int, default=115200)
    args = ap.parse_args()

    r1, d1 = test_one(args.port, args.hex, args.baud, False)
    print("[1] {} {}".format(args.port, r1))
    time.sleep(5)
    r2, d2 = test_one(args.port, args.hex, args.baud, False)
    print("[2] {} {}".format(args.port, r2))

    if r1 == "PASS" and r2 == "PASS":
        print("IDEMPOTENCY: PASS")
        return 0
    print("IDEMPOTENCY: FAIL ({} / {})".format(r1, r2))
    return 1


if __name__ == "__main__":
    sys.exit(main())