#!/usr/bin/env python3
"""M5-T1 improved soak harness: continuous serial drain + TCP reconnect.

Purpose: reproduce/fix the T7 long-run frame-capture stall. The old harness did
not read the board's 1 Hz health output during the soak; this one drains serial
in a background thread, logs it, serializes 'T' writes, and reconnects TCP.

Usage:
  python host_tools/m4_soak_v2.py --duration 300 --interval 10 --out ...
"""
import argparse
import json
import math
import os
import re
import socket
import sys
import threading
import time

try:
    import serial
except ImportError:
    print("ERROR: pyserial missing")
    sys.exit(2)

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import m1_frame_parser as parser  # noqa: E402


class SerialDrainer(threading.Thread):
    def __init__(self, ser, log_path):
        super().__init__(daemon=True)
        self.ser = ser
        self.fp = open(log_path, "wb")
        self.lock = threading.Lock()
        self.stop_evt = threading.Event()
        self.bytes_read = 0
        self.last_rx = time.time()

    def run(self):
        while not self.stop_evt.is_set():
            try:
                data = self.ser.read(self.ser.in_waiting or 1)
            except Exception:
                time.sleep(0.05)
                continue
            if data:
                with self.lock:
                    self.fp.write(data)
                    self.fp.flush()
                    self.bytes_read += len(data)
                    self.last_rx = time.time()

    def write(self, data):
        with self.lock:
            self.ser.write(data)
            self.ser.flush()

    def stop(self):
        self.stop_evt.set()
        self.join(timeout=2.0)
        self.fp.close()


def connect_tcp(host, port, timeout=3.0):
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(timeout)
    s.connect((host, port))
    return s


def recv_one(sock, timeout_s):
    buf = bytearray()
    sock.settimeout(0.2)
    deadline = time.time() + timeout_s
    while time.time() < deadline:
        try:
            chunk = sock.recv(65536)
        except socket.timeout:
            continue
        except OSError:
            return None, bytes(buf)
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
    ap.add_argument("--duration", type=float, default=300.0)
    ap.add_argument("--interval", type=float, default=10.0)
    ap.add_argument("--pre-delay", type=float, default=3.0)
    ap.add_argument("--timeout", type=float, default=8.0)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    frames_dir = os.path.join(args.out, "frames")
    os.makedirs(frames_dir, exist_ok=True)

    ser = serial.Serial(args.port, 115200, timeout=0.05, write_timeout=1)
    time.sleep(0.2)
    ser.reset_input_buffer()
    drain = SerialDrainer(ser, os.path.join(args.out, "serial.log"))
    drain.start()
    s = connect_tcp(args.board, args.tcp_port)

    drain.write(b"I"); time.sleep(0.3)
    drain.write(b"R"); time.sleep(args.pre_delay)
    start = time.time()
    print("soak-v2 start duration=%.0fs interval=%.0fs" % (args.duration, args.interval),
          flush=True)

    rows, fails = [], []
    idx = 0
    next_t = 0.0
    reconnects = 0
    while True:
        now = time.time() - start
        if now >= args.duration or next_t >= args.duration:
            break
        wait = next_t - now
        if wait > 0:
            time.sleep(wait)
        trig_t = time.time()
        try:
            drain.write(b"T")
            h, raw = recv_one(s, args.timeout)
        except Exception as exc:
            fails.append({"index": idx, "error": "serial/write", "detail": repr(exc)})
            print("frame %d: serial/write error %r" % (idx, exc), flush=True)
            try:
                s.close()
            except Exception:
                pass
            s = connect_tcp(args.board, args.tcp_port)
            reconnects += 1
            idx += 1
            next_t += args.interval
            continue
        write_ms = (time.time() - trig_t) * 1000.0
        if h is None:
            fails.append({"index": idx, "error": "no frame", "raw_bytes": len(raw),
                          "write_ms": round(write_ms, 1)})
            print("frame %d: NO FRAME raw=%d write_ms=%.0f" % (idx, len(raw), write_ms),
                  flush=True)
        else:
            open(os.path.join(frames_dir, "frame_%02d.bin" % idx), "wb").write(h["frame"])
            sm = h["samples"]
            rate = ((len(sm) - 1) * 1e6 / (sm[-1]["ts_us"] - sm[0]["ts_us"])
                    if sm[-1]["ts_us"] > sm[0]["ts_us"] else 0.0)
            row = {
                "index": idx, "t": round(trig_t - start, 2),
                "write_ms": round(write_ms, 1),
                "seq_first": h["seq_first"], "seq_last": sm[-1]["sample_seq"],
                "rate_hz": round(rate, 2), "version": h["version"],
                "crc_ok": h["crc_ok"], "seq_ok": h["seq_ok"],
                "ts_monotonic": h["ts_monotonic"],
                "flags": [n for b, n in parser.FLAG_NAMES.items() if h["flags"] & (1 << b)],
            }
            rows.append(row)
            if not (h["crc_ok"] and h["seq_ok"] and h["ts_monotonic"] and h["version"] == 2):
                fails.append({"index": idx, "error": "validation", "row": row})
            print("frame %d t=%.1fs write_ms=%.0f seq=%d..%d rate=%.2f"
                  % (idx, trig_t - start, write_ms, h["seq_first"], sm[-1]["sample_seq"], rate),
                  flush=True)
        idx += 1
        next_t += args.interval

    # 结束：K 统计、S 回合成；reader 继续 drain 以拿到 K 输出
    try:
        drain.write(b"K"); time.sleep(0.5)
        drain.write(b"S"); time.sleep(0.8)
    except Exception as exc:
        fails.append({"error": "end commands", "detail": repr(exc)})
    tail = ""
    with drain.lock:
        pass
    try:
        s.close()
    except Exception:
        pass
    drain.stop()
    try:
        tail = open(os.path.join(args.out, "serial.log"), "rb").read().decode(
            "ascii", errors="replace")
    except Exception:
        pass
    m = re.search(r"DRDY seq=\d+.*?max_us=\d+", tail)
    drdy = m.group(0) if m else ""
    report = {
        "duration_s": args.duration, "interval_s": args.interval,
        "frames_ok": len(rows), "failures": fails,
        "reconnects": reconnects,
        "serial_bytes_drained": drain.bytes_read,
        "drdy_stats": drdy,
        "frames": rows,
    }
    open(os.path.join(args.out, "soak_report.json"), "w", encoding="utf-8").write(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    print("DRDY:", drdy, flush=True)
    expected = max(1, int(args.duration // args.interval))
    ok = len(rows) >= expected - 1 and not fails
    print("serial_bytes=%d reconnects=%d frames=%d/%d"
          % (drain.bytes_read, reconnects, len(rows), expected), flush=True)
    print("RESULT:", "PASS" if ok else "FAIL", flush=True)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
