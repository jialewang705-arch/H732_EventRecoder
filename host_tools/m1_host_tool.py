#!/usr/bin/env python3
"""M1 主机采集/校验工具（T6/T7）：自动触发事件窗口、逐帧接收、校验、保存与统计。

用法示例:
    # 连续 10 帧（T6 预验收）
    python host_tools/m1_host_tool.py --port COM5 --frames 10 --out-dir out

    # T7 长稳：先空跑 20 s（等环满/收 SRC 日志），再每 60 s 触发一帧，共 10 帧
    python host_tools/m1_host_tool.py --port COM5 --frames 10 --interval 60 \
        --initial-delay 20 --raw-log soak_raw.bin --out-dir soak_frames

功能:
    - 自动发 'T' 触发；流式扫描 magic 'ER'，按 frame_len 收帧；
    - 独立实现 CRC-32/MPEG-2，校验长度/版本/类型/样本数/seq 连续/ts 单调/flags；
    - 六轴合成模式校验（ax=seq&0x7FFF，其余为质数线性模式）；
    - 保存 frame_XX.bin、report.json；可选 --raw-log 保存完整串口流（含 SRC/EVT 文本），
      便于事后统计采样速率、导出耗时、忽略计数等；
    - 跨帧校验 boot_id 恒定、event_id +1、seq 不重叠、帧间 ts 递增；
    - 串口异常自动重开并重试当前帧一次。

退出码: 0=全部通过；1=有失败；2=pyserial 缺失。
"""

import argparse
import json
import os
import sys
import time

try:
    import serial
except ImportError:
    print("ERROR: pyserial not installed (python -m pip install pyserial)")
    sys.exit(2)

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m1_frame_parser import (  # noqa: E402
    CRC_SIZE,
    HEADER_SIZE,
    MAGIC,
    SAMPLE_SIZE,
    TYPE_EVENT_WINDOW,
    VERSION,
    crc32_mpeg2,
    decode_header,
    decode_sample,
    u32,
)

FLAG_PRE_TRUNCATED = 1 << 0
FLAG_SYNTHETIC = 1 << 1
FLAG_POST_LOST = 1 << 2
FLAG_TRIG_BUTTON = 1 << 3
FLAG_TRIG_UART = 1 << 4


def open_serial(port, baud, attempts=5):
    last_err = None
    for _ in range(attempts):
        try:
            ser = serial.Serial(port, baud, timeout=0.1)
            time.sleep(0.3)
            ser.reset_input_buffer()
            return ser
        except serial.SerialException as exc:
            last_err = exc
            time.sleep(0.5)
    raise last_err


def extract_frame(buf):
    """从字节流中尝试提取一帧；返回 (frame, consumed) 或 (None, skip)。

    找不到 magic 时只丢弃到倒数第 1 个字节，保留可能是 'E' 的半截 magic，
    否则串口逐字节到达时会把 'E'/'R' 分别丢掉，永远无法同步（实际踩过的坑）。
    """
    idx = buf.find(MAGIC)
    if idx < 0:
        return None, max(0, len(buf) - 1)
    if len(buf) - idx < HEADER_SIZE:
        return None, idx
    h = decode_header(buf, idx)
    if h["version"] != VERSION or h["msg_type"] != TYPE_EVENT_WINDOW:
        return None, idx + 1
    expected = HEADER_SIZE + h["sample_count"] * SAMPLE_SIZE + CRC_SIZE
    if h["frame_len"] != expected or h["payload_len"] != h["sample_count"] * SAMPLE_SIZE:
        return None, idx + 1
    if len(buf) - idx < expected:
        return None, idx
    return bytes(buf[idx:idx + expected]), idx + expected


def pump(ser, pending, raw_fp, timeout):
    """读串口数据：追加到 pending 与 raw log；返回是否在超时前拿到一帧。"""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        data = ser.read(ser.in_waiting or 1)
        if data:
            if raw_fp is not None:
                raw_fp.write(data)
                raw_fp.flush()
            pending.extend(data)
        frame, consumed = extract_frame(bytes(pending))
        if frame is not None:
            del pending[:consumed]
            return frame
        if consumed > 0:
            del pending[:consumed]
    return None


def idle_pump(ser, pending, raw_fp, seconds):
    """在两次触发之间持续读串口，保证 raw log 完整且 pending 不膨胀。"""
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        data = ser.read(ser.in_waiting or 1)
        if data:
            if raw_fp is not None:
                raw_fp.write(data)
                raw_fp.flush()
            pending.extend(data)
        frame, consumed = extract_frame(bytes(pending))
        if consumed > 0:
            del pending[:consumed]
        # 理论上 idle 期间不会有帧；若真有（例如误触发），丢弃以免影响下一帧
        if frame is not None:
            print("WARN: unexpected frame during idle interval, discarded")


def synth_pattern_ok(sample):
    seq = sample["sample_seq"]
    exp = ((seq & 0x7FFF), (seq * 31) & 0x7FFF, (seq * 47) & 0x7FFF,
           (seq * 61) & 0x7FFF, (seq * 73) & 0x7FFF, (seq * 89) & 0x7FFF)
    got = (sample["ax"], sample["ay"], sample["az"], sample["gx"], sample["gy"], sample["gz"])
    return got == exp


def validate_frame(frame, expect_count, allow_truncated, check_pattern):
    h = decode_header(frame, 0)
    problems = []
    if h["sample_count"] != expect_count:
        if (h["flags"] & FLAG_PRE_TRUNCATED) and allow_truncated:
            pass
        else:
            problems.append(f"sample_count={h['sample_count']} (expected {expect_count})")
    crc_calc = crc32_mpeg2(frame[:h["frame_len"] - CRC_SIZE])
    crc_wire = u32(frame, h["frame_len"] - CRC_SIZE)
    if crc_calc != crc_wire:
        problems.append(f"crc mismatch calc=0x{crc_calc:08X} wire=0x{crc_wire:08X}")
    samples = [decode_sample(frame, HEADER_SIZE + i * SAMPLE_SIZE) for i in range(h["sample_count"])]
    if any(s["sample_seq"] != h["seq_first"] + i for i, s in enumerate(samples)):
        problems.append("sample seq not contiguous")
    if any(samples[i]["ts_us"] > samples[i + 1]["ts_us"] for i in range(len(samples) - 1)):
        problems.append("timestamps not monotonic")
    pattern_ok = True
    if check_pattern:
        bad = sum(0 if synth_pattern_ok(s) else 1 for s in samples)
        pattern_ok = bad == 0
        if bad:
            problems.append(f"synth pattern mismatches={bad}/{len(samples)}")
    if not (h["flags"] & FLAG_SYNTHETIC):
        problems.append("synthetic flag missing")
    if not (h["flags"] & FLAG_TRIG_UART):
        problems.append("trigger flag is not UART")
    return h, samples, problems, crc_calc, pattern_ok


def main():
    ap = argparse.ArgumentParser(description="M1 host capture/verify tool")
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--frames", type=int, default=10)
    ap.add_argument("--out-dir", default="m1_frames")
    ap.add_argument("--timeout", type=float, default=12.0, help="seconds per frame")
    ap.add_argument("--interval", type=float, default=0.0, help="seconds between frames")
    ap.add_argument("--initial-delay", type=float, default=0.0,
                    help="seconds to wait/collect before the first trigger (e.g. 20 to fill ring)")
    ap.add_argument("--raw-log", default="", help="save complete serial stream (text+frames)")
    ap.add_argument("--trigger-byte", default="T")
    ap.add_argument("--expect-count", type=int, default=960)
    ap.add_argument("--allow-truncated", action="store_true")
    ap.add_argument("--no-pattern-check", action="store_true")
    args = ap.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    trigger = args.trigger_byte.encode()
    report = {
        "port": args.port,
        "frames_requested": args.frames,
        "interval_s": args.interval,
        "initial_delay_s": args.initial_delay,
        "frames": [],
        "failures": [],
    }

    raw_fp = open(args.raw_log, "wb") if args.raw_log else None
    ser = open_serial(args.port, args.baud)
    pending = bytearray()
    if args.initial_delay > 0:
        print(f"initial delay {args.initial_delay:.1f}s (collecting SRC log, waiting for ring to fill)")
        idle_pump(ser, pending, raw_fp, args.initial_delay)

    prev = None
    for i in range(args.frames):
        frame = None
        host_dt = 0.0
        for attempt in range(2):
            try:
                t_send = time.monotonic()
                ser.write(trigger)
                ser.flush()
                frame = pump(ser, pending, raw_fp, args.timeout)
                host_dt = time.monotonic() - t_send
                if frame is not None:
                    break
                print(f"WARN frame {i}: timeout (attempt {attempt + 1}, pending {len(pending)} bytes)")
            except serial.SerialException as exc:
                print(f"WARN frame {i}: serial error ({exc}); reopening port")
                try:
                    ser.close()
                except Exception:
                    pass
                time.sleep(0.5)
                ser = open_serial(args.port, args.baud)
                pending = bytearray()
        if frame is None:
            msg = f"frame {i}: timeout after {args.timeout}s"
            print("FAIL", msg)
            report["failures"].append(msg)
            break

        h, samples, problems, crc_calc, pattern_ok = validate_frame(
            frame, args.expect_count, args.allow_truncated, not args.no_pattern_check)
        first, last = samples[0], samples[-1]
        dt = last["ts_us"] - first["ts_us"]
        rate = (len(samples) - 1) * 1e6 / dt if dt > 0 else 0.0
        frame_path = os.path.join(args.out_dir, f"frame_{i:02d}.bin")
        with open(frame_path, "wb") as f:
            f.write(frame)
        entry = {
            "index": i,
            "file": frame_path,
            "boot_id": h["boot_id"],
            "event_id": h["event_id"],
            "sample_count": h["sample_count"],
            "seq_first": h["seq_first"],
            "seq_last": last["sample_seq"],
            "ts_first_us": first["ts_us"],
            "ts_last_us": last["ts_us"],
            "rate_hz": rate,
            "flags": h["flags"],
            "pre_truncated": bool(h["flags"] & FLAG_PRE_TRUNCATED),
            "post_lost": bool(h["flags"] & FLAG_POST_LOST),
            "crc": crc_calc,
            "pattern_ok": pattern_ok,
            "host_dt_s": host_dt,
            "problems": problems,
        }
        report["frames"].append(entry)
        status = "OK" if not problems else "FAIL"
        print(f"[{i + 1}/{args.frames}] {status} boot=0x{h['boot_id']:08X} event={h['event_id']} "
              f"count={h['sample_count']} seq=[{h['seq_first']}..{last['sample_seq']}] "
              f"rate={rate:.2f}Hz crc=0x{crc_calc:08X} pattern={pattern_ok} "
              f"host_dt={host_dt:.3f}s")
        for p in problems:
            print("   problem:", p)
            report["failures"].append(f"frame {i}: {p}")

        if prev is not None:
            if h["boot_id"] != prev["boot_id"]:
                report["failures"].append(f"frame {i}: boot_id changed")
            if h["event_id"] != prev["event_id"] + 1:
                report["failures"].append(f"frame {i}: event_id not +1")
            if h["seq_first"] <= prev["seq_last"]:
                report["failures"].append(f"frame {i}: seq window overlaps previous")
            if first["ts_us"] <= prev["ts_last_us"]:
                report["failures"].append(f"frame {i}: timestamps not increasing across frames")
        prev = entry

        if args.interval > 0 and i < args.frames - 1:
            idle_pump(ser, pending, raw_fp, args.interval)

    try:
        ser.close()
    except Exception:
        pass
    if raw_fp is not None:
        raw_fp.close()
        report["raw_log"] = args.raw_log

    with open(os.path.join(args.out_dir, "report.json"), "w", encoding="utf-8") as f:
        json.dump(report, f, indent=2)
    ok = len(report["failures"]) == 0 and len(report["frames"]) == args.frames
    print()
    print(f"frames_ok={len(report['frames'])}/{args.frames} failures={len(report['failures'])}")
    for f in report["failures"]:
        print("FAIL:", f)
    print("RESULT:", "PASS" if ok else "FAIL")
    print("report:", os.path.join(args.out_dir, "report.json"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
