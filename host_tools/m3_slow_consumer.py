#!/usr/bin/env python3
"""M3-T4: slow/non-reading TCP consumer test.

1) connect, trigger a frame, do NOT read for --stall seconds;
2) expect board TCP send timeout / bounded drop (health counters), connection may close;
3) reconnect, trigger again, receive and validate one frame.

Usage:
  python host_tools/m3_slow_consumer.py --port COM5 --out out/m3_t4 --stall 10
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


def recv_one_frame(sock, timeout_s):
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


def send_trigger(port):
    import serial
    ser = serial.Serial(port, 115200, timeout=0.2, write_timeout=1)
    time.sleep(0.1)
    ser.write(b"T")
    ser.flush()
    time.sleep(0.1)
    ser.close()


def main():
    ap = argparse.ArgumentParser(description="M3-T4 slow/non-reading TCP consumer")
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--board", default="192.168.1.50")
    ap.add_argument("--tcp-port", type=int, default=5000)
    ap.add_argument("--stall", type=float, default=10.0, help="seconds to not read")
    ap.add_argument("--triggers", type=int, default=5, help="number of triggers during stall")
    ap.add_argument("--out", default="out/m3_t4")
    ap.add_argument("--timeout", type=float, default=15.0)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    result = {"stall_s": args.stall, "phase1": {}, "phase2": {}}

    s1 = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s1.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4096)
    s1.settimeout(3.0)
    s1.connect((args.board, args.tcp_port))
    print("phase1 connected; sending %d T triggers then NOT reading for %.1fs"
          % (args.triggers, args.stall))
    for _ in range(args.triggers):
        send_trigger(args.port)
        time.sleep(0.4)
    time.sleep(max(0.0, args.stall - args.triggers * 0.4))

    # check whether the board/connection closed or data is queued
    s1.settimeout(0.5)
    got = b""
    try:
        while True:
            c = s1.recv(65536)
            if not c:
                result["phase1"]["peer_closed"] = True
                break
            got += c
    except socket.timeout:
        pass
    except Exception as e:
        result["phase1"]["recv_error"] = repr(e)
    result["phase1"]["buffered_bytes_after_stall"] = len(got)
    s1.close()
    print("phase1 bytes available before close:", len(got), "closed:", result["phase1"].get("peer_closed", False))
    time.sleep(1.0)

    # Phase 2: reconnect, trigger, read one frame normally
    s2 = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s2.settimeout(3.0)
    s2.connect((args.board, args.tcp_port))
    time.sleep(0.5)  # let the board's net task accept before triggering
    print("phase2 reconnected; sending T and reading")
    send_trigger(args.port)
    frames, raw, errors = recv_one_frame(s2, args.timeout)
    s2.close()
    open(os.path.join(args.out, "phase2_raw.bin"), "wb").write(raw)
    ok = False
    if frames:
        h = frames[0]
        ok = bool(h["crc_ok"] and h["seq_ok"] and h["ts_monotonic"])
        result["phase2"] = {
            "frames": len(frames),
            "bytes": len(raw),
            "boot_id": h["boot_id"],
            "event_id": h["event_id"],
            "count": h["sample_count"],
            "crc_ok": h["crc_ok"],
            "seq_ok": h["seq_ok"],
            "ts_monotonic": h["ts_monotonic"],
            "ok": ok,
        }
        print("phase2 frame: event=%d count=%d crc_ok=%s seq_ok=%s ts_mono=%s"
              % (h["event_id"], h["sample_count"], h["crc_ok"], h["seq_ok"], h["ts_monotonic"]))
    else:
        result["phase2"] = {"frames": 0, "bytes": len(raw), "errors": errors, "ok": False}
        print("phase2: no frame, errors:", errors[:5])

    result["ok"] = ok
    open(os.path.join(args.out, "slow_consumer_report.json"), "w", encoding="utf-8").write(
        json.dumps(result, ensure_ascii=False, indent=2) + "\n")
    print("RESULT:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
