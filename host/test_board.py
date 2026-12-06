import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from test_core import run_board_test


def main():
    ap = argparse.ArgumentParser(description="Flash + self-test one Mega2560")
    ap.add_argument("port", help="COM port, e.g. COM3")
    ap.add_argument("--hex", default="firmware/mega_test.hex")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--no-flash", action="store_true")
    ap.add_argument("--json", action="store_true", help="print result as JSON")
    args = ap.parse_args()

    result, detail = run_board_test(args.port, args.hex, args.baud, args.no_flash)
    if args.json:
        import json
        print(json.dumps({"port": args.port, "result": result, "detail": detail}))
    else:
        print("[{}] RESULT: {}".format(args.port, result))
        if detail:
            print(detail)
    return 0 if result == "PASS" else (2 if result == "FLASH_FAIL" else 1)


if __name__ == "__main__":
    sys.exit(main())