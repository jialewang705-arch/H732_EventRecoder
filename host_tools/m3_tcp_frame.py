#!/usr/bin/env python3
"""M3-T2 host test: connect to NUCLEO TCP server, trigger one event frame, verify it.

Protocol: board is TCP server at 192.168.1.50:5000; host connects, sends UART 'T'
(or uses --no-trigger), receives the M1/M2 event frame (23,088 B for a full window),
validates magic/length/CRC/seq/ts with m1_frame_parser.parse_frames().

Run from repo root:
  python host_tools/m3_tcp_frame.py --port COM5 --out out/m3_tcp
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


def recv_until_frame(sock, timeout_s):
    """Read TCP stream until at least one complete valid frame is found."""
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
            return frames, bytes(buf), errors
    frames, errors = parser.parse_frames(bytes(buf))
    return frames, bytes(buf), errors


def main():
    ap = argparse.ArgumentParser(description="M3-T2: receive/verify one frame over TCP")
    ap.add_argument("--port", default="COM5", help="serial port for 'T' trigger")
    ap.add_argument("--board", default="192.168.1.50")
    ap.add_argument("--tcp-port", type=int, default=5000)
    ap.add_argument("--out", default="out/m3_t2", help="output directory")
    ap.add_argument("--timeout", type=float, default=15.0)
    ap.add_argument("--no-trigger", action="store_true", help="do not send serial 'T'")
    ap.add_argument("--real", action="store_true", help="switch board to real IMU source (v2)")
    ap.add_argument("--pre-delay", type=float, default=5.0,
                    help="seconds after 'R' before 'T' when --real")
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)

    ser = None
    if not args.no_trigger:
        try:
            import serial  # pyserial
            ser = serial.Serial(args.port, 115200, timeout=0.2, write_timeout=1)
            time.sleep(0.2)
        except Exception as e:
            print("ERROR: cannot open serial %s: %s" % (args.port, e))
            return 2

    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(3.0)
    try:
        s.connect((args.board, args.tcp_port))
    except Exception as e:
        print("ERROR: TCP connect %s:%d failed: %s" % (args.board, args.tcp_port, e))
        if ser:
            ser.close()
        return 2
    print("TCP connected to %s:%d" % (args.board, args.tcp_port))

    if ser:
        time.sleep(0.3)
        if args.real:
            ser.write(b"I"); ser.flush(); time.sleep(0.3)
            ser.write(b"R"); ser.flush(); time.sleep(0.3)
            print("sent UART 'I' + 'R' (real IMU), waiting %.1f s" % args.pre_delay)
            time.sleep(args.pre_delay)
        ser.write(b"T")
        ser.flush()
        print("sent UART trigger 'T'")
        time.sleep(0.1)

    frames, raw, errors = recv_until_frame(s, args.timeout)
    s.close()
    if ser:
        if args.real:
            ser.write(b"S"); ser.flush(); time.sleep(0.1)
        ser.close()

    open(os.path.join(args.out, "tcp_raw.bin"), "wb").write(raw)
    print("tcp_bytes=%d frames=%d errors=%d" % (len(raw), len(frames), len(errors)))
    for e in errors[:5]:
        print("ERROR:", e)

    ok = False
    summaries = []
    for i, h in enumerate(frames):
        first = h["samples"][0]
        last = h["samples"][-1]
        dt = last["ts_us"] - first["ts_us"]
        rate = (len(h["samples"]) - 1) * 1e6 / dt if dt > 0 else 0.0
        meta_size = parser.META_SIZE if h["version"] == parser.VERSION_V2 else 0
        len_ok = h["payload_len"] == (meta_size + h["sample_count"] * parser.SAMPLE_SIZE)
        frame_ok = bool(h["crc_ok"] and h["seq_ok"] and h["ts_monotonic"] and len_ok)
        ok = ok or frame_ok
        flags = [name for bit, name in parser.FLAG_NAMES.items() if h["flags"] & (1 << bit)]
        print("frame[%d] off=%d ver=%d boot=0x%08X event=%d count=%d seq=[%d..%d] "
              "rate=%.2fHz crc_ok=%s seq_ok=%s ts_mono=%s len_ok=%s flags=%s meta=%s"
              % (i, h["offset"], h["version"], h["boot_id"], h["event_id"], h["sample_count"],
                 h["seq_first"], last["sample_seq"], rate, h["crc_ok"], h["seq_ok"],
                 h["ts_monotonic"], len_ok, ",".join(flags),
                 json.dumps(h.get("meta"), ensure_ascii=False)))
        summaries.append({
            "offset": h["offset"], "version": h["version"], "boot_id": h["boot_id"],
            "event_id": h["event_id"], "count": h["sample_count"],
            "seq_first": h["seq_first"], "seq_last": last["sample_seq"],
            "rate_hz": rate, "crc_ok": h["crc_ok"], "seq_ok": h["seq_ok"],
            "ts_monotonic": h["ts_monotonic"], "frame_ok": frame_ok,
            "flags": flags, "meta": h.get("meta"),
        })
        if i == 0:
            open(os.path.join(args.out, "tcp_frame.bin"), "wb").write(h["frame"])

    report = {"ok": ok, "tcp_bytes": len(raw), "frames": summaries,
              "parser_errors": errors}
    open(os.path.join(args.out, "tcp_report.json"), "w", encoding="utf-8").write(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    print("RESULT:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
