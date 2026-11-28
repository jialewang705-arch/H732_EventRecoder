#!/usr/bin/env python3
"""Parse NUCLEO HEALTH/NET serial lines into CSV/JSON for M3-T6.

Input is a text capture from COM5 (115200) containing lines such as:
  HEALTH t=... net L=... ...
  NET t=... L=1 spd=100 fd=1 C=1 ip=192.168.1.50 ... ntx=... ...

Usage:
  python host_tools/m3_health_parse.py capture.txt --csv health.csv --json health.json
"""
import argparse
import csv
import json
import re
import sys

KV_RE = re.compile(r"([A-Za-z_][A-Za-z0-9_]*)=([^\s|]+)")


def parse_line(line):
    line = line.strip()
    if line.startswith("HEALTH"):
        kind = "HEALTH"
    elif line.startswith("NET"):
        kind = "NET"
    else:
        return None
    rec = {"kind": kind}
    for k, v in KV_RE.findall(line):
        # duplicate keys: keep first occurrence except t (always first)
        if k in rec:
            continue
        rec[k] = v
    return rec


def main():
    ap = argparse.ArgumentParser(description="Parse HEALTH/NET serial lines")
    ap.add_argument("raw")
    ap.add_argument("--csv")
    ap.add_argument("--json")
    args = ap.parse_args()

    recs = []
    with open(args.raw, "rb") as f:
        raw = f.read().decode("ascii", errors="replace")
    for line in raw.replace("\r", "\n").split("\n"):
        rec = parse_line(line)
        if rec is not None:
            recs.append(rec)

    health = [r for r in recs if r["kind"] == "HEALTH"]
    net = [r for r in recs if r["kind"] == "NET"]
    print("records=%d health=%d net=%d" % (len(recs), len(health), len(net)))

    if net:
        last = net[-1]
        fields = ("t", "L", "spd", "fd", "C", "ip", "srv", "conn",
                  "acc", "cls", "aerr", "ntx", "nerr", "tdrop", "txb", "rxb",
                  "eth", "irq", "rf", "rdrop", "tf", "te", "hz")
        print("last NET: " + " ".join("%s=%s" % (k, last[k]) for k in fields if k in last))
        # compact required-field check
        required = ["L", "spd", "fd", "C", "ip", "srv", "conn", "acc", "cls",
                    "aerr", "ntx", "nerr", "tdrop", "txb", "rxb", "eth",
                    "irq", "rf", "rdrop", "tf", "te", "hz"]
        missing = [k for k in required if k not in last]
        print("missing_fields:", missing if missing else "none")
    if health:
        last = health[-1]
        print("last HEALTH: hz=%s heap=%s ring=%s exp_ok=%s exp_nerr=%s"
              % (last.get("hz", "?"), last.get("heap", "?"),
                 last.get("p", "?"), last.get("ok", "?"),
                 last.get("nerr", "?")))

    if args.csv:
        keys = []
        for r in recs:
            for k in r:
                if k not in keys:
                    keys.append(k)
        with open(args.csv, "w", newline="", encoding="utf-8") as f:
            w = csv.DictWriter(f, fieldnames=keys)
            w.writeheader()
            w.writerows(recs)
        print("csv:", args.csv)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump(recs, f, ensure_ascii=False, indent=2)
            f.write("\n")
        print("json:", args.json)
    return 0


if __name__ == "__main__":
    sys.exit(main())
