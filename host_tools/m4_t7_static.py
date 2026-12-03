#!/usr/bin/env python3
"""M4-T7 static quality: real IMU v2 frames over TCP, no motion.

Sends 'I','R', waits pre-delay, then N triggers ('T'), receives one v2 frame per
trigger, validates CRC/seq/ts/meta, and reports accelerator magnitude / gyro bias.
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

ACC_MG = 122 / 1000.0
GYRO_MDPS = 175 / 10.0


def recv_one(sock, timeout_s):
    buf = bytearray()
    deadline = time.time() + timeout_s
    sock.settimeout(0.2)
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
    ap.add_argument("--out", default="out/m4_t7_static")
    ap.add_argument("--frames", type=int, default=5)
    ap.add_argument("--pre-delay", type=float, default=5.0)
    ap.add_argument("--timeout", type=float, default=10.0)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)

    ser = serial.Serial(args.port, 115200, timeout=0.1, write_timeout=1)
    time.sleep(0.2)
    ser.reset_input_buffer()
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(3.0)
    s.connect((args.board, args.tcp_port))
    print("connected TCP + serial")

    ser.write(b"I"); ser.flush(); time.sleep(0.3)
    ser.write(b"R"); ser.flush(); time.sleep(0.3)
    print("real source, waiting %.1fs" % args.pre_delay)
    time.sleep(args.pre_delay)

    frames = []
    summaries = []
    for i in range(args.frames):
        ser.write(b"T"); ser.flush()
        h, raw = recv_one(s, args.timeout)
        if h is None:
            print("frame %d: no frame (raw=%d)" % (i, len(raw)))
            break
        frames.append(h)
        open(os.path.join(args.out, "frame_%02d.bin" % i), "wb").write(h["frame"])
        samples = h["samples"]
        ax = [x["ax"] * ACC_MG for x in samples]
        ay = [x["ay"] * ACC_MG for x in samples]
        az = [x["az"] * ACC_MG for x in samples]
        gx = [x["gx"] * GYRO_MDPS for x in samples]
        gy = [x["gy"] * GYRO_MDPS for x in samples]
        gz = [x["gz"] * GYRO_MDPS for x in samples]
        mags = [math.sqrt(a * a + b * b + c * c) for a, b, c in zip(ax, ay, az)]
        def mean(v):
            return sum(v) / len(v)
        def std(v):
            mu = mean(v)
            return math.sqrt(sum((x - mu) ** 2 for x in v) / len(v))
        row = {
            "index": i, "count": h["sample_count"], "seq_first": h["seq_first"],
            "seq_last": samples[-1]["sample_seq"], "rate_hz": (
                (len(samples) - 1) * 1e6 / (samples[-1]["ts_us"] - samples[0]["ts_us"])
                if samples[-1]["ts_us"] > samples[0]["ts_us"] else 0.0),
            "crc_ok": h["crc_ok"], "seq_ok": h["seq_ok"], "ts_monotonic": h["ts_monotonic"],
            "version": h["version"], "flags": [n for b, n in parser.FLAG_NAMES.items()
                                               if h["flags"] & (1 << b)],
            "accel_mean_mg": [round(mean(ax), 2), round(mean(ay), 2), round(mean(az), 2)],
            "accel_std_mg": [round(std(ax), 2), round(std(ay), 2), round(std(az), 2)],
            "accel_mag_mean_mg": round(mean(mags), 2),
            "gyro_mean_mdps": [round(mean(gx), 2), round(mean(gy), 2), round(mean(gz), 2)],
            "gyro_std_mdps": [round(std(gx), 2), round(std(gy), 2), round(std(gz), 2)],
        }
        summaries.append(row)
        print("frame %d: seq %d..%d rate %.2f |a| %.2f mg gyro_mean %s mdps"
              % (i, row["seq_first"], row["seq_last"], row["rate_hz"],
                 row["accel_mag_mean_mg"], row["gyro_mean_mdps"]))

    ser.write(b"S"); ser.flush(); time.sleep(0.2)
    s.close(); ser.close()

    report = {"frames": summaries, "frame_count": len(summaries)}
    open(os.path.join(args.out, "static_report.json"), "w", encoding="utf-8").write(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    ok = len(summaries) == args.frames and all(
        r["crc_ok"] and r["seq_ok"] and r["ts_monotonic"] and r["version"] == 2
        for r in summaries)
    print("RESULT:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
