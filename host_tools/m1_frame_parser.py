#!/usr/bin/env python3
"""M1 事件窗口帧离线解析/校验（T5 最小工具；T6 会扩展成正式 host 工具）。

用法:
    python host_tools/m1_frame_parser.py raw_capture.bin
    python host_tools/m1_frame_parser.py raw_capture.bin --out-frame frame.bin
    python host_tools/m1_frame_parser.py raw_capture.bin --json summary.json

原始抓包里可能混有文本日志（BOOT/SRC/EVT），本工具按 magic 'ER' 扫描帧；
校验项：magic/version/type、长度自洽、payload_len == count*24、CRC-32/MPEG-2、
样本序号连续、时间戳单调。返回码 0 表示至少解析出 1 个合法帧，1 表示失败。
"""

import argparse
import json
import struct
import sys

MAGIC = b"ER"
VERSION = 0x01
VERSION_V1 = 0x01
VERSION_V2 = 0x02
TYPE_EVENT_WINDOW = 0x01
HEADER_SIZE = 44
META_SIZE = 16
SAMPLE_SIZE = 24
CRC_SIZE = 4

FLAG_NAMES = {
    0: "pre_truncated",
    1: "synthetic",
    2: "post_lost",
    3: "trigger_button",
    4: "trigger_uart",
    5: "real_imu",
}
TRIGGER_NAMES = {0: "none", 1: "button", 2: "uart"}


def crc32_mpeg2(data: bytes) -> int:
    crc = 0xFFFFFFFF
    for b in data:
        crc ^= b << 24
        for _ in range(8):
            if crc & 0x80000000:
                crc = ((crc << 1) ^ 0x04C11DB7) & 0xFFFFFFFF
            else:
                crc = (crc << 1) & 0xFFFFFFFF
    return crc


def u16(buf, off):
    return int.from_bytes(buf[off:off + 2], "little")


def u32(buf, off):
    return int.from_bytes(buf[off:off + 4], "little")


def u64(buf, off):
    return int.from_bytes(buf[off:off + 8], "little")


def decode_header(buf, off):
    h = {
        "magic": buf[off:off + 2],
        "version": buf[off + 2],
        "msg_type": buf[off + 3],
        "trigger_reason": buf[off + 4],
        "reserved0": buf[off + 5],
        "boot_id": u32(buf, off + 6),
        "event_id": u32(buf, off + 10),
        "sample_rate_hz": u16(buf, off + 14),
        "pre_ms": u16(buf, off + 16),
        "post_ms": u16(buf, off + 18),
        "sample_count": u16(buf, off + 20),
        "seq_first": u32(buf, off + 22),
        "ts_first_us": u64(buf, off + 26),
        "flags": u16(buf, off + 34),
        "payload_len": u32(buf, off + 36),
        "frame_len": u32(buf, off + 40),
    }
    return h


def decode_sample(buf, off):
    return {
        "ts_us": u64(buf, off),
        "sample_seq": u32(buf, off + 8),
        "ax": int.from_bytes(buf[off + 12:off + 14], "little", signed=True),
        "ay": int.from_bytes(buf[off + 14:off + 16], "little", signed=True),
        "az": int.from_bytes(buf[off + 16:off + 18], "little", signed=True),
        "gx": int.from_bytes(buf[off + 18:off + 20], "little", signed=True),
        "gy": int.from_bytes(buf[off + 20:off + 22], "little", signed=True),
        "gz": int.from_bytes(buf[off + 22:off + 24], "little", signed=True),
    }


def decode_meta(buf, off):
    return {
        "sensor_id": u16(buf, off),
        "accel_fs_g_x100": u16(buf, off + 2),
        "gyro_fs_dps": u16(buf, off + 4),
        "odr_hz": u16(buf, off + 6),
        "flags2": u16(buf, off + 8),
        "fifo_watermark": u16(buf, off + 10),
        "reserved": u32(buf, off + 12),
    }


def parse_frames(raw: bytes):
    frames = []
    errors = []
    off = 0
    while True:
        idx = raw.find(MAGIC, off)
        if idx < 0:
            break
        if len(raw) - idx < HEADER_SIZE:
            errors.append(f"offset {idx}: truncated header")
            break
        h = decode_header(raw, idx)
        if h["version"] not in (VERSION_V1, VERSION_V2) or h["msg_type"] != TYPE_EVENT_WINDOW:
            off = idx + 1
            continue
        version = h["version"]
        meta_size = META_SIZE if version == VERSION_V2 else 0
        sample_offset = HEADER_SIZE + meta_size
        count = h["sample_count"]
        payload = count * SAMPLE_SIZE
        expected_payload = meta_size + payload
        expected_frame = HEADER_SIZE + expected_payload + CRC_SIZE
        if h["payload_len"] != expected_payload or h["frame_len"] != expected_frame:
            errors.append(f"offset {idx}: length mismatch "
                          f"payload={h['payload_len']}/{expected_payload} "
                          f"frame={h['frame_len']}/{expected_frame}")
            off = idx + 1
            continue
        if len(raw) - idx < expected_frame:
            errors.append(f"offset {idx}: truncated frame ({len(raw) - idx}/{expected_frame})")
            break
        frame = raw[idx:idx + expected_frame]
        crc_calc = crc32_mpeg2(frame[:expected_frame - CRC_SIZE])
        crc_wire = u32(frame, expected_frame - CRC_SIZE)
        meta = decode_meta(frame, HEADER_SIZE) if meta_size else None
        samples = [decode_sample(frame, sample_offset + i * SAMPLE_SIZE) for i in range(count)]
        seq_ok = all(s["sample_seq"] == h["seq_first"] + i for i, s in enumerate(samples))
        ts_ok = all(samples[i]["ts_us"] <= samples[i + 1]["ts_us"] for i in range(len(samples) - 1))
        h["crc_calc"] = crc_calc
        h["crc_wire"] = crc_wire
        h["crc_ok"] = crc_calc == crc_wire
        h["seq_ok"] = seq_ok
        h["ts_monotonic"] = ts_ok
        h["meta"] = meta
        h["sample_offset"] = sample_offset
        h["samples"] = samples
        h["offset"] = idx
        h["frame"] = frame
        frames.append(h)
        off = idx + expected_frame
    return frames, errors


def main():
    ap = argparse.ArgumentParser(description="Parse/verify M1 event window frames")
    ap.add_argument("raw", help="raw binary capture (text logs allowed)")
    ap.add_argument("--out-frame", help="write first valid frame to this file")
    ap.add_argument("--json", help="write summary JSON")
    args = ap.parse_args()

    raw = open(args.raw, "rb").read()
    frames, errors = parse_frames(raw)
    print(f"raw_bytes={len(raw)} frames={len(frames)} errors={len(errors)}")
    for e in errors:
        print("ERROR:", e)

    ok_all = True
    summaries = []
    for i, h in enumerate(frames):
        flags = [name for bit, name in FLAG_NAMES.items() if h["flags"] & (1 << bit)]
        first = h["samples"][0]
        last = h["samples"][-1]
        dt = last["ts_us"] - first["ts_us"]
        rate = (len(h["samples"]) - 1) * 1e6 / dt if dt > 0 else 0.0
        line = (f"frame[{i}] off={h['offset']} ver={h['version']} boot=0x{h['boot_id']:08X} "
                f"event={h['event_id']} trig={TRIGGER_NAMES.get(h['trigger_reason'], '?')} "
                f"count={h['sample_count']} seq=[{h['seq_first']}..{last['sample_seq']}] "
                f"ts=[{first['ts_us']}..{last['ts_us']}] rate={rate:.2f}Hz "
                f"flags={','.join(flags)} crc=0x{h['crc_calc']:08X} "
                f"crc_ok={h['crc_ok']} seq_ok={h['seq_ok']} ts_mono={h['ts_monotonic']}")
        print(line)
        if h.get("meta"):
            print("  meta=" + json.dumps(h["meta"], ensure_ascii=False))
        if not (h["crc_ok"] and h["seq_ok"] and h["ts_monotonic"]):
            ok_all = False
        summaries.append({
            "offset": h["offset"],
            "version": h["version"],
            "boot_id": h["boot_id"],
            "event_id": h["event_id"],
            "trigger_reason": h["trigger_reason"],
            "sample_count": h["sample_count"],
            "seq_first": h["seq_first"],
            "seq_last": last["sample_seq"],
            "ts_first_us": first["ts_us"],
            "ts_last_us": last["ts_us"],
            "rate_hz": rate,
            "flags": flags,
            "meta": h.get("meta"),
            "crc": h["crc_calc"],
            "crc_ok": h["crc_ok"],
            "seq_ok": h["seq_ok"],
            "ts_monotonic": h["ts_monotonic"],
        })

    if args.out_frame and frames:
        with open(args.out_frame, "wb") as f:
            f.write(frames[0]["frame"])
        print(f"wrote first frame -> {args.out_frame} ({len(frames[0]['frame'])} bytes)")
    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump({"frames": summaries, "errors": errors}, f, indent=2)
        print(f"wrote summary -> {args.json}")

    if not frames or not ok_all:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
