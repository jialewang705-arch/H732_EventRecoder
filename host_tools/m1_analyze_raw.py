#!/usr/bin/env python3
"""M1 原始串口日志分析（T7 验收辅助）。

从 `m1_host_tool.py --raw-log` 保存的完整串口流中提取文本行，统计：
  - SRC 采样统计（A1：10 分钟速率、Δt 分布、序号单调）
  - 环覆盖关系（A2：ovw == seq-4096、cnt==4096）
  - EVT 窗口摘要（pre/post/total、截断/丢样/忽略、触发→READY 延迟）
  - EXPORT 导出摘要（字节数、CRC、导出耗时）
  - BOOT 行数（长稳期间是否复位）

用法:
    python host_tools/m1_analyze_raw.py soak_raw.bin [--json soak_summary.json]
"""

import argparse
import json
import re
import sys

SRC_RE = re.compile(
    r"SRC seq=(\d+) ovw=(\d+) cnt=(\d+) isr=(\d+) rate=(\d+)Hz t=(\d+)us")
EVT_RE = re.compile(
    r"EVT trig=(\d+) pre=(\d+) post=(\d+) total=(\d+) first=(\d+) last=(\d+) "
    r"t0=(\d+) t1=(\d+) lat=(\d+)us trunc=(\d+) lost=(\d+) ign=(\d+) n=(\d+)")
EXPORT_RE = re.compile(r"EXPORT bytes=(\d+) crc=0x([0-9A-Fa-f]+) dur=(\d+)us")
BOOT_RE = re.compile(r"BOOT H723_EventRecorder M1 fw=([\w.]+) boot=0x([0-9A-Fa-f]+)")


def text_lines(raw: bytes):
    txt = raw.decode("ascii", errors="ignore")
    return txt.replace("\r", "").split("\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("raw")
    ap.add_argument("--json")
    args = ap.parse_args()

    raw = open(args.raw, "rb").read()
    lines = text_lines(raw)
    srcs, evts, exports, boots = [], [], [], []
    for ln in lines:
        m = SRC_RE.search(ln)
        if m:
            srcs.append({
                "seq": int(m.group(1)), "ovw": int(m.group(2)), "cnt": int(m.group(3)),
                "isr": int(m.group(4)), "rate": int(m.group(5)), "t": int(m.group(6)),
            })
            continue
        m = EVT_RE.search(ln)
        if m:
            evts.append({
                "trig": int(m.group(1)), "pre": int(m.group(2)), "post": int(m.group(3)),
                "total": int(m.group(4)), "first": int(m.group(5)), "last": int(m.group(6)),
                "t0": int(m.group(7)), "t1": int(m.group(8)), "lat": int(m.group(9)),
                "trunc": int(m.group(10)), "lost": int(m.group(11)),
                "ign": int(m.group(12)), "n": int(m.group(13)),
            })
            continue
        m = EXPORT_RE.search(ln)
        if m:
            exports.append({"bytes": int(m.group(1)), "crc": int(m.group(2), 16),
                            "dur": int(m.group(3))})
            continue
        m = BOOT_RE.search(ln)
        if m:
            boots.append({"fw": m.group(1), "boot_id": int(m.group(2), 16)})

    summary = {"raw_bytes": len(raw), "src_lines": len(srcs), "evt_count": len(evts),
               "export_count": len(exports), "boot_count": len(boots)}
    ok = True

    if len(srcs) >= 2:
        s0, s1 = srcs[0], srcs[-1]
        dseq = s1["seq"] - s0["seq"]
        dt = s1["t"] - s0["t"]
        avg_rate = dseq * 1e6 / dt if dt > 0 else 0.0
        deltas = []
        for a, b in zip(srcs, srcs[1:]):
            d = b["t"] - a["t"]
            if d > 0:
                deltas.append((b["seq"] - a["seq"]) * 1e6 / d)
        deltas_sorted = sorted(deltas)
        mono = all(b["seq"] > a["seq"] and b["t"] > a["t"] for a, b in zip(srcs, srcs[1:]))
        ovw_bad = [s for s in srcs if s["seq"] > 4096 and (s["ovw"] != s["seq"] - 4096 or s["cnt"] != 4096)]
        summary["src"] = {
            "seq_first": s0["seq"], "seq_last": s1["seq"],
            "t_first_us": s0["t"], "t_last_us": s1["t"],
            "duration_s": dt / 1e6,
            "avg_rate_hz": avg_rate,
            "min_rate_hz": deltas_sorted[0] if deltas_sorted else None,
            "max_rate_hz": deltas_sorted[-1] if deltas_sorted else None,
            "monotonic": mono,
            "overwrite_relation_violations": len(ovw_bad),
            "overwritten_last": s1["ovw"],
            "count_last": s1["cnt"],
        }
        if not mono or ovw_bad:
            ok = False
        if abs(avg_rate - 240.0) / 240.0 > 0.01:
            ok = False
    else:
        summary["src"] = None
        ok = False

    if evts:
        lats = [e["lat"] for e in evts]
        summary["evt"] = {
            "count": len(evts),
            "pre_counts": sorted(set(e["pre"] for e in evts)),
            "post_counts": sorted(set(e["post"] for e in evts)),
            "totals": sorted(set(e["total"] for e in evts)),
            "truncated": sum(1 for e in evts if e["trunc"]),
            "lost": sum(1 for e in evts if e["lost"]),
            "ignored": [e["ign"] for e in evts],
            "latency_us_min": min(lats), "latency_us_max": max(lats),
            "latency_us_avg": sum(lats) / len(lats),
        }
    else:
        summary["evt"] = None
        ok = False

    if exports:
        durs = [e["dur"] for e in exports]
        summary["export"] = {
            "count": len(exports),
            "bytes": sorted(set(e["bytes"] for e in exports)),
            "dur_us_min": min(durs), "dur_us_max": max(durs),
            "dur_us_avg": sum(durs) / len(durs),
            "crc_unique": len(set(e["crc"] for e in exports)),
        }
    else:
        summary["export"] = None
        ok = False

    summary["boot_ids"] = sorted(set(b["boot_id"] for b in boots))
    if boots:
        ok = False  # 长稳期间不应出现 BOOT（复位）
    summary["ok"] = ok

    print(json.dumps(summary, indent=2, ensure_ascii=False))
    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump(summary, f, indent=2, ensure_ascii=False)
        print("wrote", args.json)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
