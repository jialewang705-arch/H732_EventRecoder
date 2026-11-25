#!/usr/bin/env python3
"""M1 主机采集/校验工具（T6）：自动触发事件窗口、逐帧接收、校验、保存与统计。

用法示例:
    python host_tools/m1_host_tool.py --port COM5 --frames 10 --out-dir out/

流程（每帧）:
    1. 向串口发送触发字节 'T'（M1 调试命令）；
    2. 在超时时间内从串口流中扫描 magic 'ER'，读够 frame_len 字节；
    3. 校验版本/长度/CRC/seq 连续/ts 单调/样本数/flags；
    4. 保存 frame_XX.bin，并记录 event_id、seq 范围、速率、主机观察到的时延。

跨帧校验:
    - boot_id 不变（同一启动）；
    - event_id 逐帧 +1；
    - 后一帧的 seq_first > 前一帧 seq_last（窗口不重叠）；
    - 帧间时间戳递增。

健壮性:
    - 串口打开/读取失败会自动重开并重试当前帧一次（ST-LINK VCP 偶发 "device not
      recognized" 的 ClearCommError，已在实际运行中遇到过）；
    - 超时/坏帧会记录到 report.json 并以非 0 退出。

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

    注意：找不到 magic 时只丢弃到倒数第 1 个字节，保留可能是 'E' 的半截 magic，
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


def read_frame(ser, timeout):
    buf = bytearray()
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        data = ser.read(ser.in_waiting or 1)
        if data:
            buf.extend(data)
        frame, consumed = extract_frame(bytes(buf))
        if frame is not None:
            return frame, len(buf)
        if consumed > 0:
            buf = buf[consumed:]
    return None, len(buf)


def validate_frame(frame, expect_count, allow_truncated):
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
    if not (h["flags"] & FLAG_SYNTHETIC):
        problems.append("synthetic flag missing")
    if not (h["flags"] & FLAG_TRIG_UART):
        problems.append("trigger flag is not UART")
    return h, samples, problems, crc_calc


def main():
    ap = argparse.ArgumentParser(description="M1 host capture/verify tool")
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--frames", type=int, default=10)
    ap.add_argument("--out-dir", default="m1_frames")
    ap.add_argument("--timeout", type=float, default=12.0, help="seconds per frame")
    ap.add_argument("--trigger-byte", default="T")
    ap.add_argument("--expect-count", type=int, default=960)
    ap.add_argument("--allow-truncated", action="store_true")
    args = ap.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    trigger = args.trigger_byte.encode()
    report = {"port": args.port, "frames_requested": args.frames, "frames": [], "failures": []}

    ser = open_serial(args.port, args.baud)
    prev = None
    for i in range(args.frames):
        frame = None
        host_dt = 0.0
        for attempt in range(2):
            try:
                ser.reset_input_buffer()
                t_send = time.monotonic()
                ser.write(trigger)
                ser.flush()
                frame, leftover = read_frame(ser, args.timeout)
                host_dt = time.monotonic() - t_send
                if frame is not None:
                    break
                print(f"WARN frame {i}: timeout (attempt {attempt + 1}, leftover {leftover} bytes)")
            except serial.SerialException as exc:
                print(f"WARN frame {i}: serial error ({exc}); reopening port")
                try:
                    ser.close()
                except Exception:
                    pass
                time.sleep(0.5)
                ser = open_serial(args.port, args.baud)
        if frame is None:
            msg = f"frame {i}: timeout after {args.timeout}s"
            print("FAIL", msg)
            report["failures"].append(msg)
            break

        h, samples, problems, crc_calc = validate_frame(frame, args.expect_count, args.allow_truncated)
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
            "crc": crc_calc,
            "host_dt_s": host_dt,
            "problems": problems,
        }
        report["frames"].append(entry)
        status = "OK" if not problems else "FAIL"
        print(f"[{i + 1}/{args.frames}] {status} boot=0x{h['boot_id']:08X} event={h['event_id']} "
              f"count={h['sample_count']} seq=[{h['seq_first']}..{last['sample_seq']}] "
              f"rate={rate:.2f}Hz crc=0x{crc_calc:08X} host_dt={host_dt:.3f}s")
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

    try:
        ser.close()
    except Exception:
        pass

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
