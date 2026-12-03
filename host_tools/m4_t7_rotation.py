#!/usr/bin/env python3
"""M4-T7 known-rotation guided capture (real source, v2 frames over TCP).

Timeline (relative to 'START'):
  0-5s    still (baseline)
  5-10s   rotate +90 deg about module X
  10-15s  hold
  15-20s  rotate back -90 deg about X
  20-25s  hold
  25-30s  rotate +90 deg about Y
  30-35s  hold
  35-40s  rotate back -90 deg about Y
  40-45s  hold
  45-50s  rotate +90 deg about Z
  50-55s  hold
  55-60s  rotate back -90 deg about Z
  60-65s  still

Frames are triggered at t=3,8,...,58 (every 5s); each frame contains the
preceding ~2s, so the trigger times sample the motions/holds.
"""
import argparse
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

PHASES = [
    (0, 5, "still baseline"),
    (5, 10, "X +90"),
    (10, 15, "hold"),
    (15, 20, "X -90 (back)"),
    (20, 25, "hold"),
    (25, 30, "Y +90"),
    (30, 35, "hold"),
    (35, 40, "Y -90 (back)"),
    (40, 45, "hold"),
    (45, 50, "Z +90"),
    (50, 55, "hold"),
    (55, 60, "Z -90 (back)"),
    (60, 65, "still"),
]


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


def phase_at(t):
    for a, b, name in PHASES:
        if a <= t < b:
            return name
    return "after"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--board", default="192.168.1.50")
    ap.add_argument("--tcp-port", type=int, default=5000)
    ap.add_argument("--out", default="out/m4_t7_rotation")
    ap.add_argument("--pre-delay", type=float, default=3.0)
    ap.add_argument("--interval", type=float, default=5.0)
    ap.add_argument("--duration", type=float, default=62.0)
    ap.add_argument("--timeout", type=float, default=8.0)
    ap.add_argument("--quick", action="store_true", help="only 2 frames, for dry-run")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    frames_dir = os.path.join(args.out, "frames")
    os.makedirs(frames_dir, exist_ok=True)

    if args.quick:
        args.duration = min(args.duration, 12.0)
        args.interval = 5.0

    ser = serial.Serial(args.port, 115200, timeout=0.1, write_timeout=1)
    time.sleep(0.2)
    ser.reset_input_buffer()
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(3.0)
    s.connect((args.board, args.tcp_port))
    print("TCP+serial connected; starting real source", flush=True)

    ser.write(b"I"); ser.flush(); time.sleep(0.3)
    ser.write(b"R"); ser.flush()
    time.sleep(args.pre_delay)
    start = time.time()
    print("START (t=0)  duration=%.0fs" % args.duration, flush=True)
    for a, b, name in PHASES:
        if a >= args.duration:
            break
        print("  t=%2d..%2ds : %s" % (a, b, name), flush=True)

    rows = []
    idx = 0
    next_t = 3.0
    while True:
        now = time.time() - start
        if now >= args.duration:
            break
        if next_t >= args.duration:
            break
        wait = next_t - now
        if wait > 0:
            time.sleep(wait)
        ser.write(b"T"); ser.flush()
        t_trig = time.time() - start
        h, raw = recv_one(s, args.timeout)
        if h is None:
            print("frame %d: NO FRAME at t=%.1f raw=%d" % (idx, t_trig, len(raw)), flush=True)
        else:
            open(os.path.join(frames_dir, "frame_%02d.bin" % idx), "wb").write(h["frame"])
            sm = h["samples"]
            gx = sum(x["gx"] for x in sm) / len(sm) * 17.5
            gy = sum(x["gy"] for x in sm) / len(sm) * 17.5
            gz = sum(x["gz"] for x in sm) / len(sm) * 17.5
            ax = sum(x["ax"] for x in sm) / len(sm) * 0.122
            ay = sum(x["ay"] for x in sm) / len(sm) * 0.122
            az = sum(x["az"] for x in sm) / len(sm) * 0.122
            gmax = max(max(abs(x["gx"]), abs(x["gy"]), abs(x["gz"])) for x in sm) * 17.5
            row = {
                "index": idx, "trigger_t": round(t_trig, 2), "phase": phase_at(t_trig),
                "seq_first": h["seq_first"], "seq_last": sm[-1]["sample_seq"],
                "version": h["version"], "crc_ok": h["crc_ok"],
                "seq_ok": h["seq_ok"], "ts_monotonic": h["ts_monotonic"],
                "gyro_mean_mdps": [round(gx, 1), round(gy, 1), round(gz, 1)],
                "gyro_max_abs_mdps": round(gmax, 1),
                "accel_mean_mg": [round(ax, 1), round(ay, 1), round(az, 1)],
            }
            rows.append(row)
            print("frame %d t=%.1fs %-16s gyro_mean=%s accel_mean=%s"
                  % (idx, t_trig, row["phase"], row["gyro_mean_mdps"],
                     row["accel_mean_mg"]), flush=True)
        idx += 1
        next_t += args.interval

    ser.write(b"S"); ser.flush(); time.sleep(0.2)
    s.close(); ser.close()

    report = {"duration_s": args.duration, "phases": PHASES, "frames": rows}
    open(os.path.join(args.out, "rotation_report.json"), "w", encoding="utf-8").write(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    ok = (len(rows) >= 2 and all(r["crc_ok"] and r["seq_ok"] and r["ts_monotonic"]
                                 and r["version"] == 2 for r in rows))
    print("RESULT:", "PASS" if ok else "FAIL", flush=True)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
