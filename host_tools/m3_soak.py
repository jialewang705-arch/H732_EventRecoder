#!/usr/bin/env python3
"""M3-T7 soak: 10-minute health capture + periodic TCP frame transfers.

Single process owns COM5 (health log + 'T' trigger), so it can capture the board's
HEALTH/NET lines while exercising TCP. Every --interval seconds it connects, triggers,
receives and validates one 23,088 B frame, then closes.

Usage:
  python host_tools/m3_soak.py --port COM5 --out out/m3_t7 --minutes 10 --interval 30
"""
import argparse
import json
import os
import socket
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import m1_frame_parser as parser  # noqa: E402


def recv_frame(sock, timeout_s=12.0):
    buf = bytearray()
    deadline = time.time() + timeout_s
    sock.settimeout(0.2)
    while time.time() < deadline:
        try:
            chunk = sock.recv(65536)
        except socket.timeout:
            continue
        if not chunk:
            break
        buf += chunk
        frames, errors = parser.parse_frames(bytes(buf))
        if frames:
            return frames[0], bytes(buf), errors
    return None, bytes(buf), []


def main():
    ap = argparse.ArgumentParser(description="M3-T7 soak test")
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--board", default="192.168.1.50")
    ap.add_argument("--tcp-port", type=int, default=5000)
    ap.add_argument("--minutes", type=float, default=10.0)
    ap.add_argument("--interval", type=float, default=30.0)
    ap.add_argument("--out", default="out/m3_t7")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)

    import serial
    ser = serial.Serial(args.port, 115200, timeout=0.05)
    log = bytearray()
    records = []
    start = time.time()
    next_frame = start + 2.0
    end = start + args.minutes * 60.0

    while time.time() < end:
        try:
            n = ser.in_waiting
            if n:
                log += ser.read(n)
        except Exception as e:
            records.append({"t": round(time.time() - start, 1), "error": "serial:%r" % e})
            break

        if time.time() >= next_frame:
            rec = {"t": round(time.time() - start, 1)}
            try:
                s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                s.settimeout(3.0)
                s.connect((args.board, args.tcp_port))
                time.sleep(0.5)
                ser.write(b"T")
                ser.flush()
                frame, raw, errors = recv_frame(s)
                s.close()
                if frame is not None:
                    rec.update({
                        "ok": bool(frame["crc_ok"] and frame["seq_ok"] and frame["ts_monotonic"]),
                        "boot_id": frame["boot_id"], "event_id": frame["event_id"],
                        "count": frame["sample_count"], "bytes": len(raw),
                        "crc_ok": frame["crc_ok"], "seq_ok": frame["seq_ok"],
                        "ts_monotonic": frame["ts_monotonic"],
                    })
                else:
                    rec.update({"ok": False, "errors": errors, "bytes": len(raw)})
            except Exception as e:
                rec.update({"ok": False, "error": repr(e)})
            records.append(rec)
            print("frame t=%.1fs ok=%s event=%s" % (
                rec["t"], rec.get("ok"), rec.get("event_id", "?")), flush=True)
            next_frame += args.interval
            if next_frame < time.time():  # stay on schedule after a slow frame
                next_frame = time.time() + args.interval
        time.sleep(0.02)

    ser.close()
    open(os.path.join(args.out, "soak_serial.txt"), "wb").write(bytes(log))
    summary = {
        "minutes": args.minutes,
        "interval_s": args.interval,
        "frames_total": len(records),
        "frames_ok": sum(1 for r in records if r.get("ok")),
        "records": records,
    }
    open(os.path.join(args.out, "soak_report.json"), "w", encoding="utf-8").write(
        json.dumps(summary, ensure_ascii=False, indent=2) + "\n")
    print("frames_total=%d frames_ok=%d" % (summary["frames_total"], summary["frames_ok"]))
    return 0 if summary["frames_total"] and summary["frames_ok"] == summary["frames_total"] else 1


if __name__ == "__main__":
    sys.exit(main())
