#!/usr/bin/env python3
"""M4-T7 one-axis known-rotation capture (real v2 frames over TCP).

Timeline after START (one axis only):
  0-3s still; 3-7s rotate +90 about selected axis; 7-11s hold;
  11-15s rotate back to 0; 15-18s still.
Frames triggered at t=3,6,9,12,15.
"""
import argparse
import json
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
    ap.add_argument("--axis", required=True, choices=["X", "Y", "Z"])
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--board", default="192.168.1.50")
    ap.add_argument("--tcp-port", type=int, default=5000)
    ap.add_argument("--out", required=True)
    ap.add_argument("--pre-delay", type=float, default=10.0)
    ap.add_argument("--timeout", type=float, default=8.0)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    frames_dir = os.path.join(args.out, "frames")
    os.makedirs(frames_dir, exist_ok=True)

    ser = serial.Serial(args.port, 115200, timeout=0.1, write_timeout=1)
    time.sleep(0.2)
    ser.reset_input_buffer()
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(3.0)
    s.connect((args.board, args.tcp_port))
    print("connected; starting real source; axis=%s" % args.axis, flush=True)

    ser.write(b"I"); ser.flush(); time.sleep(0.3)
    ser.write(b"R"); ser.flush()
    time.sleep(args.pre_delay)
    start = time.time()
    print("START axis=%s: 0-3 still, 3-7 +90, 7-11 hold, 11-15 back, 15-18 still"
          % args.axis, flush=True)

    rows = []
    next_t = 3.0
    idx = 0
    while next_t <= 15.0:
        wait = next_t - (time.time() - start)
        if wait > 0:
            time.sleep(wait)
        ser.write(b"T"); ser.flush()
        t_trig = time.time() - start
        h, raw = recv_one(s, args.timeout)
        if h is None:
            print("frame %d: NO FRAME t=%.1f raw=%d" % (idx, t_trig, len(raw)), flush=True)
        else:
            open(os.path.join(frames_dir, "frame_%02d.bin" % idx), "wb").write(h["frame"])
            sm = h["samples"]
            def mean(v):
                return sum(v) / len(v)
            def peak(v):
                return max(v, key=abs)
            gx = [x["gx"] for x in sm]
            gy = [x["gy"] for x in sm]
            gz = [x["gz"] for x in sm]
            ax = [x["ax"] for x in sm]
            ay = [x["ay"] for x in sm]
            az = [x["az"] for x in sm]
            row = {
                "index": idx, "t": round(t_trig, 2),
                "seq_first": h["seq_first"], "seq_last": sm[-1]["sample_seq"],
                "crc_ok": h["crc_ok"], "seq_ok": h["seq_ok"],
                "ts_monotonic": h["ts_monotonic"], "version": h["version"],
                "gyro_mean_mdps": [round(mean(gx) * 17.5, 1),
                                   round(mean(gy) * 17.5, 1),
                                   round(mean(gz) * 17.5, 1)],
                "gyro_peak_mdps": [round(peak(gx) * 17.5, 1),
                                   round(peak(gy) * 17.5, 1),
                                   round(peak(gz) * 17.5, 1)],
                "accel_mean_mg": [round(mean(ax) * 0.122, 1),
                                  round(mean(ay) * 0.122, 1),
                                  round(mean(az) * 0.122, 1)],
            }
            rows.append(row)
            print("frame %d t=%.1fs gyro_mean=%s peak=%s accel=%s"
                  % (idx, t_trig, row["gyro_mean_mdps"], row["gyro_peak_mdps"],
                     row["accel_mean_mg"]), flush=True)
        idx += 1
        next_t += 3.0

    ser.write(b"S"); ser.flush(); time.sleep(0.2)
    s.close(); ser.close()
    report = {"axis": args.axis, "frames": rows}
    open(os.path.join(args.out, "axis_report.json"), "w", encoding="utf-8").write(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    ok = (len(rows) >= 4 and all(r["crc_ok"] and r["seq_ok"] and r["ts_monotonic"]
                                 and r["version"] == 2 for r in rows))
    print("RESULT:", "PASS" if ok else "FAIL", flush=True)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
