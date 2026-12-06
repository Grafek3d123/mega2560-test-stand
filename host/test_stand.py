import argparse
import csv
import json
import os
import sys
import time
from datetime import datetime

from serial.tools import list_ports

sys.path.insert(0, os.path.dirname(__file__))
from test_core import test_one


def ports_now(vid=None, pid=None):
    out = []
    for p in list_ports.comports():
        if vid is not None and p.vid != vid:
            continue
        if pid is not None and p.pid != pid:
            continue
        out.append(p.device)
    return set(out)


def log_result(path, fmt, port, result, detail):
    if fmt == "json":
        obj = {"timestamp": datetime.now().isoformat(timespec="seconds"),
               "port": port, "result": result, "detail": detail}
        with open(path, "a", encoding="utf-8") as f:
            f.write(json.dumps(obj) + "\n")
    else:
        new = not os.path.exists(path)
        with open(path, "a", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            if new:
                w.writerow(["timestamp", "port", "result", "detail"])
            w.writerow([datetime.now().isoformat(timespec="seconds"), port, result, detail])


def watch(hexfile, baud, no_flash, report, fmt, vid, pid, poll=1.0):
    print("Watch mode: plug a board. Ctrl+C to stop.")
    known = ports_now(vid, pid)
    try:
        while True:
            time.sleep(poll)
            current = ports_now(vid, pid)
            new_ports = current - known
            for port in sorted(new_ports):
                print("\n[{}] new board detected".format(port))
                time.sleep(2.0)
                result, detail = test_one(port, hexfile, baud, no_flash)
                print("[{}] RESULT: {}".format(port, result))
                log_result(report, fmt, port, result, detail)
                while port in ports_now(vid, pid):
                    time.sleep(1.0)
                print("[{}] unplugged".format(port))
            known = current
    except KeyboardInterrupt:
        print("\nStopped.")


def main():
    ap = argparse.ArgumentParser(description="Test stand for many Mega2560 boards")
    ap.add_argument("ports", nargs="*", help="COM ports to test (optional)")
    ap.add_argument("--hex", default="firmware/mega_test.hex")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--no-flash", action="store_true")
    ap.add_argument("--report", default="test_results.jsonl")
    ap.add_argument("--format", choices=["json", "csv"], default="json")
    ap.add_argument("--vid", type=lambda x: int(x, 0), default=0x2341)
    ap.add_argument("--pid", type=lambda x: int(x, 0), default=0x0042)
    ap.add_argument("--all-vid", action="store_true", help="ignore VID/PID filter")
    ap.add_argument("--watch", action="store_true", help="watch for plugged boards")
    args = ap.parse_args()

    vid = None if args.all_vid else args.vid
    pid = None if args.all_vid else args.pid

from board_profiles import get_profile

# after parse args, if not all_vid and vid/pid default, use profile
prof = get_profile("atmega2560")
if not args.all_vid and args.vid == 0x2341 and args.pid == 0x0042:
    args.vid = prof["vid"]
    args.pid = prof["pid"]
        watch(args.hex, args.baud, args.no_flash, args.report, args.format, vid, pid)
        return 0

    if not args.ports:
        args.ports = sorted(ports_now(vid, pid))
        if not args.ports:
            print("No matching ports found.")
            return 1

    for port in args.ports:
        print("\n[{}] testing...".format(port))
        result, detail = test_one(port, args.hex, args.baud, args.no_flash)
        print("[{}] RESULT: {}".format(port, result))
        log_result(args.report, args.format, port, result, detail)
    return 0


if __name__ == "__main__":
    sys.exit(main())