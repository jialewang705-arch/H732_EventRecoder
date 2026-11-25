#!/usr/bin/env python3
"""M2 acceptance capture helper (soak / storm / reset).

ASCII only (Windows console). Requires pyserial and pyocd (both in DSH Python).

Modes:
  soak   : reset, capture for --duration seconds, send 'T' every --trigger-every s
  storm  : reset, wait 3 s for the ring, send --triggers 'T' back-to-back, capture --duration s
  reset  : repeat N times: reset_and_halt -> open serial -> resume -> capture BOOT line

The raw output is saved for offline parsing (m1_frame_parser.py for binary frames,
this script's JSON for the HEALTH lines).

Examples:
  python host_tools/m2_accept.py soak  --duration 600 --trigger-every 30 --raw soak.bin --json soak.json
  python host_tools/m2_accept.py storm --triggers 15 --duration 30 --raw storm.bin --json storm.json
  python host_tools/m2_accept.py reset --cycles 3 --out resets.txt
"""
import argparse
import json
import re
import sys
import time

import serial
from pyocd.core.helpers import ConnectHelper

PORT = "COM5"
BAUD = 115200
TARGET = "stm32h723xx"

HEALTH_RE = re.compile(r"HEALTH t=(\d+) hal=(\d+) dt=(\d+)ms cpu=(\d+)% heap=(\d+) min=(\d+) "
                       r"\| hwm A(\d+) C(\d+) W(\d+) E(\d+) H(\d+) I(\d+) "
                       r"\| ring p=(\d+) ovw=(\d+) isr=(\d+) hz=(\d+) "
                       r"\| q smp=(\d+)/(\d+) uart=(\d+)/(\d+) trig=(\d+)/(\d+) exp=(\d+)/(\d+) free=(\d+) "
                       r"\| trig q=(\d+) rx=(\d+) drop=(\d+) "
                       r"\| uart b=(\d+) drop=(\d+) err=(\d+) btn=(\d+) "
                       r"\| win rd=(\d+) ok=(\d+) bad=(\d+) drop=(\d+) "
                       r"\| exp done=(\d+) ok=(\d+) to=(\d+) err=(\d+) logdrop=(\d+) last=(\d+)-(\d+) "
                       r"\| st=(\S+) acq=(\d+) cmd=(\d+) win=(\d+) exp=(\d+) led=(\d+)")


def reset_and_halt():
    s = ConnectHelper.session_with_chosen_probe(target_override=TARGET)
    if s is None:
        raise RuntimeError("no pyocd session")
    s.open()
    t = s.target
    t.reset_and_halt()
    return s, t


def open_serial():
    ser = serial.Serial(PORT, BAUD, timeout=0.05)
    time.sleep(0.15)
    ser.reset_input_buffer()
    return ser


def read_for(ser, duration, trigger_every=0.0, trigger_byte=b"T"):
    data = bytearray()
    t0 = time.time()
    next_trig = (t0 + trigger_every) if trigger_every > 0 else None
    while (time.time() - t0) < duration:
        if (next_trig is not None) and (time.time() >= next_trig):
            ser.write(trigger_byte)
            next_trig += trigger_every
        n = ser.in_waiting
        if n:
            data += ser.read(n)
        else:
            time.sleep(0.005)
    return bytes(data)


def parse_health(text):
    rows = []
    for m in HEALTH_RE.finditer(text):
        g = m.groups()
        rows.append({
            "t": int(g[0]), "hal": int(g[1]), "dt_ms": int(g[2]), "cpu": int(g[3]),
            "heap": int(g[4]), "heap_min": int(g[5]),
            "hwm_acq": int(g[6]), "hwm_cmd": int(g[7]), "hwm_win": int(g[8]),
            "hwm_exp": int(g[9]), "hwm_health": int(g[10]), "hwm_idle": int(g[11]),
            "produced": int(g[12]), "overwritten": int(g[13]), "isr": int(g[14]), "hz": int(g[15]),
            "q_smp": int(g[16]), "q_smp_max": int(g[17]),
            "q_uart": int(g[18]), "q_uart_max": int(g[19]),
            "q_trig": int(g[20]), "q_trig_max": int(g[21]),
            "q_exp": int(g[22]), "q_exp_max": int(g[23]), "free": int(g[24]),
            "trig_q": int(g[25]), "trig_rx": int(g[26]), "trig_drop": int(g[27]),
            "uart_b": int(g[28]), "uart_drop": int(g[29]), "uart_err": int(g[30]), "btn": int(g[31]),
            "win_rd": int(g[32]), "win_ok": int(g[33]), "win_bad": int(g[34]), "win_drop": int(g[35]),
            "exp_done": int(g[36]), "exp_ok": int(g[37]), "exp_to": int(g[38]),
            "exp_err": int(g[39]), "logdrop": int(g[40]),
            "last_first": int(g[41]), "last_last": int(g[42]),
            "states": g[43], "acq_loops": int(g[44]), "cmd_loops": int(g[45]),
            "win_loops": int(g[46]), "exp_loops": int(g[47]), "led": int(g[48]),
        })
    return rows


def summarize(rows):
    if not rows:
        return {"health_lines": 0}
    first, last = rows[0], rows[-1]
    dt_s = (last["t"] - first["t"]) / 1000.0
    out = {
        "health_lines": len(rows),
        "trace_start_tick": first["t"],
        "trace_end_tick": last["t"],
        "trace_seconds": round(dt_s, 3),
        "produced_first": first["produced"],
        "produced_last": last["produced"],
        "isr_first": first["isr"],
        "isr_last": last["isr"],
        "avg_rate_hz": round((last["produced"] - first["produced"]) / dt_s, 3) if dt_s > 0 else None,
        "max_overwritten": max(r["overwritten"] for r in rows),
        "min_heap": min(r["heap"] for r in rows),
        "min_heap_min": min(r["heap_min"] for r in rows),
        "min_hwm": {k: min(r[k] for r in rows) for k in
                    ("hwm_acq", "hwm_cmd", "hwm_win", "hwm_exp", "hwm_health", "hwm_idle")},
        "max_queue_max": {k: max(r[k] for r in rows) for k in
                          ("q_smp_max", "q_uart_max", "q_trig_max", "q_exp_max")},
        "max_cpu": max(r["cpu"] for r in rows),
        "trig_q": last["trig_q"], "trig_rx": last["trig_rx"], "trig_drop": last["trig_drop"],
        "uart_bytes": last["uart_b"], "uart_drop": last["uart_drop"], "uart_err": last["uart_err"],
        "btn": last["btn"],
        "win_rd": last["win_rd"], "win_ok": last["win_ok"], "win_bad": last["win_bad"],
        "win_drop": last["win_drop"],
        "exp_done": last["exp_done"], "exp_ok": last["exp_ok"],
        "exp_to": last["exp_to"], "exp_err": last["exp_err"], "logdrop": last["logdrop"],
        "last_win_first": last["last_first"], "last_win_last": last["last_last"],
        "states": last["states"],
        "hz_min": min(r["hz"] for r in rows if r["t"] > 0),
        "hz_max": max(r["hz"] for r in rows if r["t"] > 0),
    }
    return out


def mode_soak(args):
    s, t = reset_and_halt()
    ser = open_serial()
    t.resume()
    s.close()
    data = read_for(ser, args.duration, trigger_every=args.trigger_every)
    ser.close()
    with open(args.raw, "wb") as f:
        f.write(data)
    rows = parse_health(data.decode("ascii", errors="replace"))
    summary = summarize(rows)
    summary["mode"] = "soak"
    summary["raw_bytes"] = len(data)
    summary["trigger_every_s"] = args.trigger_every
    with open(args.json, "w", encoding="ascii") as f:
        json.dump(summary, f, indent=2)
    print(json.dumps(summary, indent=2))
    return rows, data


def mode_storm(args):
    s, t = reset_and_halt()
    ser = open_serial()
    t.resume()
    s.close()
    time.sleep(args.warmup)
    for _ in range(args.triggers):
        ser.write(b"T")
        time.sleep(args.gap)
    data = read_for(ser, args.duration)
    ser.close()
    with open(args.raw, "wb") as f:
        f.write(data)
    rows = parse_health(data.decode("ascii", errors="replace"))
    summary = summarize(rows)
    summary["mode"] = "storm"
    summary["triggers_sent"] = args.triggers
    summary["raw_bytes"] = len(data)
    with open(args.json, "w", encoding="ascii") as f:
        json.dump(summary, f, indent=2)
    print(json.dumps(summary, indent=2))
    return rows, data


def mode_reset(args):
    lines = []
    for i in range(args.cycles):
        s, t = reset_and_halt()
        ser = open_serial()
        t.resume()
        data = read_for(ser, 3.0)
        ser.close()
        s.close()
        text = data.decode("ascii", errors="replace")
        boot = [ln for ln in text.splitlines() if ln.startswith("BOOT")]
        line = boot[0] if boot else "(no BOOT captured)"
        lines.append((i, line))
        time.sleep(0.5)
    with open(args.out, "w", encoding="ascii") as f:
        for i, ln in lines:
            f.write("RESET %d: %s\n" % (i, ln))
    for i, ln in lines:
        print("RESET %d: %s" % (i, ln))
    return lines


def main():
    ap = argparse.ArgumentParser(description="M2 acceptance capture helper")
    sub = ap.add_subparsers(dest="mode", required=True)

    p = sub.add_parser("soak")
    p.add_argument("--duration", type=float, default=600.0)
    p.add_argument("--trigger-every", type=float, default=30.0)
    p.add_argument("--raw", required=True)
    p.add_argument("--json", required=True)
    p.set_defaults(func=mode_soak)

    p = sub.add_parser("storm")
    p.add_argument("--triggers", type=int, default=15)
    p.add_argument("--gap", type=float, default=0.05)
    p.add_argument("--warmup", type=float, default=3.0)
    p.add_argument("--duration", type=float, default=30.0)
    p.add_argument("--raw", required=True)
    p.add_argument("--json", required=True)
    p.set_defaults(func=mode_storm)

    p = sub.add_parser("reset")
    p.add_argument("--cycles", type=int, default=3)
    p.add_argument("--out", required=True)
    p.set_defaults(func=mode_reset)

    args = ap.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
