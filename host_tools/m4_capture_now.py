#!/usr/bin/env python3
"""M4-T7 helper: trigger and capture one v2 frame without changing source mode.

Assumes the board is already in real source mode ('R'). Sends UART 'T', receives
one frame over TCP, saves it, and prints gyro/accel means.
"""
import argparse
import glob
import json
import math
import os
import socket
import sys
import time

try:
    import serial
except ImportError:
    print("ERROR: pyserial missing")
    sys.exit(2)

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import m1_frame_parser as parser  # noqa: E402


def recv_one(sock, timeout_s):
    buf = bytearray()
    sock.settimeout(0.2)
    deadline = time.time() + timeout_s
    while time.time() < deadline:
        try:
            chunk = sock.recv(65536)
        except socket.timeout:
            continue
        if not chunk:
            return None, bytes(buf)
        buf += chunk
        frames, errors = parser.parse_frames(bytes(buf))
        if frames:
            return frames[0], bytes(buf)
    return None, bytes(buf)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--board", default="192.168.1.50")
    ap.add_argument("--tcp-port", type=int, default=5000)
    ap.add_argument("--out", required=True)
    ap.add_argument("--timeout", type=float, default=10.0)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)

    ser = serial.Serial(args.port, 115200, timeout=0.1, write_timeout=1)
    time.sleep(0.2)
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(3.0)
    s.connect((args.board, args.tcp_port))
    ser.write(b"T"); ser.flush()
    h, raw = recv_one(s, args.timeout)
    s.close(); ser.close()
    open(os.path.join(args.out, "raw_tcp.bin"), "wb").write(raw)
    if h is None:
        print("NO FRAME raw=%d" % len(raw))
        return 1
    open(os.path.join(args.out, "frame.bin"), "wb").write(h["frame"])
    sm = h["samples"]
    def mean(a):
        return sum(x[a] for x in sm) / len(sm)
    ax = [round(mean(a) * 0.122, 1) for a in ("ax", "ay", "az")]
    gy = [round(mean(a) * 17.5, 1) for a in ("gx", "gy", "gz")]
    gpeak = [round(max(sm, key=lambda x: abs(x[a]))[a] * 17.5, 1) for a in ("gx", "gy", "gz")]
    rec = {
        "count": h["sample_count"], "version": h["version"],
        "seq_first": h["seq_first"], "seq_last": sm[-1]["sample_seq"],
        "rate_hz": (len(sm) - 1) * 1e6 / (sm[-1]["ts_us"] - sm[0]["ts_us"]),
        "crc_ok": h["crc_ok"], "seq_ok": h["seq_ok"], "ts_monotonic": h["ts_monotonic"],
        "accel_mean_mg": ax, "gyro_mean_mdps": gy, "gyro_peak_mdps": gpeak,
        "flags": [n for b, n in parser.FLAG_NAMES.items() if h["flags"] & (1 << b)],
        "meta": h.get("meta"),
    }
    open(os.path.join(args.out, "capture.json"), "w", encoding="utf-8").write(
        json.dumps(rec, ensure_ascii=False, indent=2) + "\n")
    print(json.dumps(rec, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
