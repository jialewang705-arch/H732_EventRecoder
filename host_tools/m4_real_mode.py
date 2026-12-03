#!/usr/bin/env python3
"""M4-T7 helper: switch board real/synthetic source without capturing.

Usage:
  python host_tools/m4_real_mode.py --on
  python host_tools/m4_real_mode.py --off
"""
import argparse
import sys
import time

try:
    import serial
except ImportError:
    print("ERROR: pyserial missing")
    sys.exit(2)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--on", action="store_true")
    ap.add_argument("--off", action="store_true")
    args = ap.parse_args()
    if not args.on and not args.off:
        print("need --on or --off")
        return 2
    ser = serial.Serial(args.port, 115200, timeout=0.2, write_timeout=1)
    time.sleep(0.2)
    if args.on:
        ser.write(b"I"); ser.flush(); time.sleep(0.3)
        ser.write(b"R"); ser.flush(); time.sleep(0.5)
        print("sent I + R (real source)")
    else:
        ser.write(b"S"); ser.flush(); time.sleep(0.3)
        print("sent S (synthetic source)")
    ser.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
