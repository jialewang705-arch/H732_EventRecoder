#!/usr/bin/env python3
"""M5-T2 fault-injection matrix (network/host side, synthetic source).

Tests:
  A. TCP reconnect after closing mid-frame
  B. slow consumer (no read for 6 s)
  C. no TCP client during trigger, then reconnect
  D. trigger storm (10 quick 'T')
  E. unknown UART commands
Each test ends with a valid frame after recovery.
"""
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
from m4_soak_v2 import SerialDrainer, connect_tcp, recv_one  # noqa: E402

PORT = "COM5"
BOARD = "192.168.1.50"
TCP_PORT = 5000
OUT = sys.argv[1] if len(sys.argv) > 1 else "out/m5_t2"
os.makedirs(OUT, exist_ok=True)
os.makedirs(os.path.join(OUT, "frames"), exist_ok=True)


def frame_ok(h):
    return bool(h and h["crc_ok"] and h["seq_ok"] and h["ts_monotonic"] and
                h["version"] == 1 and h["sample_count"] == 960)


def main():
    ser = serial.Serial(PORT, 115200, timeout=0.05, write_timeout=1)
    time.sleep(0.2)
    ser.reset_input_buffer()
    drain = SerialDrainer(ser, os.path.join(OUT, "serial.log"))
    drain.start()
    time.sleep(0.5)
    results = {}

    # A: connect, trigger, read only part, close, reconnect, get valid frame
    s = connect_tcp(BOARD, TCP_PORT)
    drain.write(b"T")
    time.sleep(0.5)
    try:
        s.recv(2048)
    except Exception:
        pass
    s.close()
    time.sleep(0.5)
    s = connect_tcp(BOARD, TCP_PORT)
    drain.write(b"T")
    h, raw = recv_one(s, 10.0)
    results["A_reconnect_midframe"] = {"ok": frame_ok(h), "raw_bytes": len(raw),
                                       "seq": h["seq_first"] if h else None}
    open(os.path.join(OUT, "frames", "A.bin"), "wb").write(h["frame"] if h else b"")
    s.close()

    # B: slow consumer, no read 6 s, then read; expect either frame or documented timeout
    s = connect_tcp(BOARD, TCP_PORT)
    drain.write(b"T")
    time.sleep(6.0)
    h, raw = recv_one(s, 5.0)
    results["B_slow_consumer"] = {"ok": frame_ok(h), "raw_bytes": len(raw),
                                  "seq": h["seq_first"] if h else None,
                                  "note": "6s no-read; server send timeout is 5s"}
    open(os.path.join(OUT, "frames", "B.bin"), "wb").write(h["frame"] if h else b"")
    s.close()
    time.sleep(0.5)
    s = connect_tcp(BOARD, TCP_PORT)
    drain.write(b"T")
    h, raw = recv_one(s, 10.0)
    results["B_after_reconnect"] = {"ok": frame_ok(h), "raw_bytes": len(raw),
                                    "seq": h["seq_first"] if h else None}
    s.close()

    # C: no TCP client while triggering; UART fallback; then reconnect + valid frame
    time.sleep(0.5)
    drain.write(b"T")
    time.sleep(3.0)
    s = connect_tcp(BOARD, TCP_PORT)
    drain.write(b"T")
    h, raw = recv_one(s, 10.0)
    results["C_no_client_then_reconnect"] = {"ok": frame_ok(h), "raw_bytes": len(raw),
                                             "seq": h["seq_first"] if h else None}
    open(os.path.join(OUT, "frames", "C.bin"), "wb").write(h["frame"] if h else b"")
    s.close()

    # D: trigger storm (10x), wait, then one clean frame
    s = connect_tcp(BOARD, TCP_PORT)
    for _ in range(10):
        drain.write(b"T")
        time.sleep(0.02)
    time.sleep(3.0)
    drain.write(b"T")
    h, raw = recv_one(s, 10.0)
    results["D_trigger_storm"] = {"ok": frame_ok(h), "raw_bytes": len(raw),
                                  "seq": h["seq_first"] if h else None,
                                  "note": "10 quick triggers; window slots may drop"}
    open(os.path.join(OUT, "frames", "D.bin"), "wb").write(h["frame"] if h else b"")

    # E: unknown UART commands, then valid frame on same client
    drain.write(b"Z" * 20)
    time.sleep(0.5)
    drain.write(b"T")
    h, raw = recv_one(s, 10.0)
    results["E_unknown_uart"] = {"ok": frame_ok(h), "raw_bytes": len(raw),
                                 "seq": h["seq_first"] if h else None}
    open(os.path.join(OUT, "frames", "E.bin"), "wb").write(h["frame"] if h else b"")
    s.close()
    drain.stop()

    all_ok = all(v.get("ok") for k, v in results.items()
                 if k in ("A_reconnect_midframe", "B_after_reconnect",
                          "C_no_client_then_reconnect", "D_trigger_storm",
                          "E_unknown_uart"))
    report = {"results": results, "all_recovery_ok": all_ok,
              "serial_bytes": drain.bytes_read}
    open(os.path.join(OUT, "fault_report.json"), "w", encoding="utf-8").write(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    for k, v in results.items():
        print(k, v)
    print("RESULT:", "PASS" if all_ok else "FAIL")
    return 0 if all_ok else 1


if __name__ == "__main__":
    sys.exit(main())
