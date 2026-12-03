#!/usr/bin/env python3
"""M4-T6 host capture/verify: real IMU (v2) event frame over UART.

Usage:
  python host_tools/m4_host_tool.py --port COM5 --out out/m4_t6 --pre-delay 5
"""
import argparse
import json
import os
import sys
import time

try:
    import serial
except ImportError:
    print("ERROR: pyserial not installed")
    sys.exit(2)

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import m1_frame_parser as parser  # noqa: E402

FLAG_SYNTHETIC = 1 << 1
FLAG_TRIG_UART = 1 << 4
FLAG_REAL_IMU = 1 << 5


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--out", default="out/m4_t6")
    ap.add_argument("--pre-delay", type=float, default=5.0,
                    help="seconds after 'R' before 'T' (pre-window fill)")
    ap.add_argument("--timeout", type=float, default=12.0)
    ap.add_argument("--keep-real", action="store_true",
                    help="do not send 'S' after capture")
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)
    ser = serial.Serial(args.port, args.baud, timeout=0.1, write_timeout=1)
    time.sleep(0.3)
    ser.reset_input_buffer()

    ser.write(b"I"); ser.flush(); time.sleep(0.3)
    ser.write(b"R"); ser.flush(); time.sleep(0.3)
    time.sleep(args.pre_delay)
    ser.write(b"T"); ser.flush()

    raw = bytearray()
    deadline = time.time() + args.timeout
    frames = []
    errors = []
    while time.time() < deadline:
        chunk = ser.read(ser.in_waiting or 1)
        if not chunk:
            continue
        raw += chunk
        frames, errors = parser.parse_frames(bytes(raw))
        if frames:
            break

    if not args.keep_real:
        ser.write(b"S"); ser.flush(); time.sleep(0.2)
    ser.close()

    open(os.path.join(args.out, "uart_raw.bin"), "wb").write(raw)
    print("raw_bytes=%d frames=%d errors=%d" % (len(raw), len(frames), len(errors)))
    for e in errors[:5]:
        print("ERROR:", e)

    ok = False
    summaries = []
    for i, h in enumerate(frames):
        first = h["samples"][0]
        last = h["samples"][-1]
        dt = last["ts_us"] - first["ts_us"]
        rate = (len(h["samples"]) - 1) * 1e6 / dt if dt > 0 else 0.0
        meta = h.get("meta") or {}
        flags = [name for bit, name in parser.FLAG_NAMES.items() if h["flags"] & (1 << bit)]
        v2_ok = (h["version"] == parser.VERSION_V2 and
                 h.get("meta") is not None and
                 h["sample_count"] == 960)
        flags_ok = (not (h["flags"] & FLAG_SYNTHETIC)) and (h["flags"] & FLAG_REAL_IMU)
        meta_ok = (meta.get("sensor_id") == 1 and
                   meta.get("accel_fs_g_x100") == 400 and
                   meta.get("gyro_fs_dps") == 500 and
                   meta.get("odr_hz") == 240)
        frame_ok = bool(h["crc_ok"] and h["seq_ok"] and h["ts_monotonic"] and
                        v2_ok and flags_ok and meta_ok)
        ok = ok or frame_ok
        print("frame[%d] ver=%d boot=0x%08X event=%d count=%d seq=[%d..%d] "
              "rate=%.2fHz crc_ok=%s seq_ok=%s ts_mono=%s flags=%s meta=%s"
              % (i, h["version"], h["boot_id"], h["event_id"], h["sample_count"],
                 h["seq_first"], last["sample_seq"], rate, h["crc_ok"], h["seq_ok"],
                 h["ts_monotonic"], ",".join(flags), json.dumps(meta, ensure_ascii=False)))
        summaries.append({
            "version": h["version"], "boot_id": h["boot_id"], "event_id": h["event_id"],
            "count": h["sample_count"], "seq_first": h["seq_first"],
            "seq_last": last["sample_seq"], "rate_hz": rate, "flags": flags,
            "meta": meta, "crc_ok": h["crc_ok"], "seq_ok": h["seq_ok"],
            "ts_monotonic": h["ts_monotonic"], "frame_ok": frame_ok,
        })
        if i == 0:
            open(os.path.join(args.out, "frame_v2.bin"), "wb").write(h["frame"])

    report = {"ok": ok, "raw_bytes": len(raw), "frames": summaries,
              "parser_errors": errors}
    open(os.path.join(args.out, "report.json"), "w", encoding="utf-8").write(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    print("RESULT:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
