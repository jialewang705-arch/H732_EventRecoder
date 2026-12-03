#!/usr/bin/env python3
"""M4-T7 30-min real-source soak over TCP.

Starts real source ('R'), triggers one v2 event frame every 60 s, validates
CRC/seq/ts/meta, and at the end reads DRDY stats ('K') then returns to synthetic.
"""
import argparse
import json
import math
import os
import re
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
    ap.add_argument("--out", default="out/m4_t7_soak")
    ap.add_argument("--duration", type=float, default=1800.0)
    ap.add_argument("--interval", type=float, default=60.0)
    ap.add_argument("--pre-delay", type=float, default=5.0)
    ap.add_argument("--timeout", type=float, default=12.0)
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
    print("connected; starting real source", flush=True)

    ser.write(b"I"); ser.flush(); time.sleep(0.3)
    ser.write(b"R"); ser.flush()
    time.sleep(args.pre_delay)
    start = time.time()
    print("soak start, duration %.0fs, interval %.0fs" % (args.duration, args.interval), flush=True)

    rows = []
    fails = []
    next_t = 0.0
    idx = 0
    while True:
        now = time.time() - start
        if now >= args.duration:
            break
        wait = next_t - (time.time() - start)
        if wait > 0:
            time.sleep(wait)
        ser.write(b"T"); ser.flush()
        h, raw = recv_one(s, args.timeout)
        if h is None:
            fails.append({"index": idx, "error": "no frame", "raw_bytes": len(raw)})
            print("frame %d: NO FRAME raw=%d" % (idx, len(raw)), flush=True)
        else:
            open(os.path.join(frames_dir, "frame_%02d.bin" % idx), "wb").write(h["frame"])
            sm = h["samples"]
            rate = ((len(sm) - 1) * 1e6 / (sm[-1]["ts_us"] - sm[0]["ts_us"])
                    if sm[-1]["ts_us"] > sm[0]["ts_us"] else 0.0)
            v2_ok = (h["version"] == 2 and h.get("meta") is not None
                     and h["sample_count"] == 960)
            flags_ok = (not (h["flags"] & (1 << 1))) and bool(h["flags"] & (1 << 5))
            meta = h.get("meta") or {}
            meta_ok = (meta.get("sensor_id") == 1 and
                       meta.get("accel_fs_g_x100") == 400 and
                       meta.get("gyro_fs_dps") == 500 and
                       meta.get("odr_hz") == 240)
            frame_ok = bool(h["crc_ok"] and h["seq_ok"] and h["ts_monotonic"] and
                            v2_ok and flags_ok and meta_ok)
            ax = [x["ax"] * 0.122 for x in sm]
            ay = [x["ay"] * 0.122 for x in sm]
            az = [x["az"] * 0.122 for x in sm]
            mag = [math.sqrt(a * a + b * b + c * c) for a, b, c in zip(ax, ay, az)]
            row = {
                "index": idx, "ok": frame_ok, "seq_first": h["seq_first"],
                "seq_last": sm[-1]["sample_seq"],
                "rate_hz": rate, "crc_ok": h["crc_ok"], "seq_ok": h["seq_ok"],
                "ts_monotonic": h["ts_monotonic"], "v2_ok": v2_ok,
                "flags_ok": flags_ok, "meta_ok": meta_ok,
                "accel_mag_avg_mg": round(sum(mag) / len(mag), 2),
                "accel_mag_min_mg": round(min(mag), 2),
                "accel_mag_max_mg": round(max(mag), 2),
                "gyro_mean_mdps": [round(sum(x["gx"] for x in sm) / len(sm) * 17.5, 1),
                                    round(sum(x["gy"] for x in sm) / len(sm) * 17.5, 1),
                                    round(sum(x["gz"] for x in sm) / len(sm) * 17.5, 1)],
            }
            rows.append(row)
            if not frame_ok:
                fails.append({"index": idx, "error": "validation", "row": row})
            print("frame %d: seq %d..%d rate %.2f |a| %.2f mg ok=%s"
                  % (idx, row["seq_first"], row["seq_last"], rate,
                     row["accel_mag_avg_mg"], frame_ok), flush=True)
        idx += 1
        next_t += args.interval

    # 补足到 duration，确保真实源连续运行满 30 min
    remain = args.duration - (time.time() - start)
    if remain > 0:
        time.sleep(remain)

    # 读 DRDY 统计（不停止），再回合成
    ser.reset_input_buffer()
    ser.write(b"K"); ser.flush(); time.sleep(0.8)
    ser.write(b"S"); ser.flush(); time.sleep(0.3)
    serial_txt = b""
    t_end = time.time() + 2.0
    while time.time() < t_end:
        n = ser.in_waiting
        if n:
            serial_txt += ser.read(n)
        else:
            time.sleep(0.01)
    ser.close(); s.close()

    text = serial_txt.decode("ascii", errors="replace")
    m = re.search(r"DRDY seq=\d+.*?max_us=\d+", text)
    drdy_stats = m.group(0) if m else ""
    open(os.path.join(args.out, "serial_tail.txt"), "w", encoding="utf-8").write(text)
    report = {
        "duration_requested_s": args.duration,
        "frames_requested": idx,
        "frames_ok": len(rows),
        "failures": fails,
        "drdy_stats": drdy_stats,
        "frames": rows,
    }
    open(os.path.join(args.out, "soak_report.json"), "w", encoding="utf-8").write(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    ok = len(rows) >= max(1, int(args.duration / args.interval) - 1) and not fails
    print("DRDY:", drdy_stats, flush=True)
    print("RESULT:", "PASS" if ok else "FAIL", flush=True)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
