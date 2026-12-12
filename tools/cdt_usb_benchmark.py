#!/usr/bin/env python3
"""Benchmark RTT cho CDT qua USB Type-C (UART0 / CP2102).

Không cần CDT Control. Firmware đã có sẵn các lệnh:
  0x22 USB_DATA_SYSTEM    -> "$USB \" CDT ... $END\\n"
  0x23 USB_STATUS_SYSTEM  -> "[USB] 23 XXXX"

Cài đặt:
  pip install pyserial

Chạy:
  python tools/cdt_usb_benchmark.py -p COM4 -c 500
  python tools/cdt_usb_benchmark.py -p COM4 -b 1000000 -c 500 --cmd 0x22
"""

import argparse
import statistics
import sys
import time

try:
    import serial
except ImportError:
    print("Thieu pyserial. Cai bang: pip install pyserial", file=sys.stderr)
    sys.exit(1)

CMD_DATA_SYSTEM = 0x22
CMD_STATUS_SYSTEM = 0x23


def auto_int(value: str) -> int:
    return int(value, 0)


def build_frame(cmd: int, size: int) -> bytes:
    """Frame co dinh: '$USB <cmd> $END\\n' + padding cho du size bytes."""
    body = f"$USB {chr(cmd)} $END\n".encode("ascii")
    if len(body) > size:
        raise ValueError(f"size too small: {len(body)} > {size}")
    return body + b" " * (size - len(body))


def expected_response(cmd: int) -> tuple[bytes, int]:
    if cmd == CMD_DATA_SYSTEM:
        return b'$USB "', 5 + 1 + 20  # toi thieu co '$USB "'
    return b"[USB] 23", 13


def read_response(ser, cmd: int, timeout: float) -> bytes:
    prefix, min_len = expected_response(cmd)
    deadline = time.monotonic() + timeout
    buf = bytearray()

    while time.monotonic() < deadline:
        waiting = ser.in_waiting
        chunk = ser.read(waiting if waiting > 0 else 1)
        if not chunk:
            continue
        buf.extend(chunk)
        if prefix in buf and len(buf) >= min_len:
            if cmd == CMD_DATA_SYSTEM and b"$END\n" in buf:
                return bytes(buf)
            if cmd == CMD_STATUS_SYSTEM:
                return bytes(buf)
    raise TimeoutError("khong nhan duoc response")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("-p", "--port", required=True, help="Vi du COM4")
    ap.add_argument("-b", "--baud", type=int, default=115200)
    ap.add_argument("-c", "--count", type=int, default=100)
    ap.add_argument("--cmd", type=auto_int, default=CMD_DATA_SYSTEM,
                    help="0x22 = data system, 0x23 = status system")
    ap.add_argument("--size", type=int, default=512,
                    help="Kich thuoc frame. Mac dinh 512 (xem lu y ben duoi)")
    ap.add_argument("-t", "--timeout", type=float, default=2.0)
    args = ap.parse_args()

    # firmware: uint8_t data[512] trong usb_instruction_t
    if args.size > 512:
        print("WARNING: firmware chi co buffer 512 bytes. "
              f"size={args.size} co the lam tran bo nho.", file=sys.stderr)

    frame = build_frame(args.cmd, args.size)
    rtts = []
    lost = 0
    recv_bytes = 0
    t_start = time.perf_counter()

    with serial.Serial(args.port, args.baud, timeout=0.1) as ser:
        time.sleep(0.2)
        ser.reset_input_buffer()
        ser.reset_output_buffer()

        print(f"PORT={args.port} BAUD={args.baud} CMD=0x{args.cmd:02X} "
              f"FRAME={args.size} COUNT={args.count}")

        for i in range(args.count):
            # Bo cac log ESP-IDF con ton du (DEBUG_MODE=1 se rat nhieu)
            while ser.in_waiting:
                ser.read(ser.in_waiting)

            t0 = time.perf_counter()
            ser.write(frame)
            ser.flush()
            try:
                resp = read_response(ser, args.cmd, args.timeout)
                recv_bytes += len(resp)
            except TimeoutError:
                lost += 1
                continue
            t1 = time.perf_counter()
            rtts.append((t1 - t0) * 1000.0)

            if (i + 1) % 100 == 0:
                print(f"  {i + 1}/{args.count}")

    if not rtts:
        print("Khong co response nao. Kiem tra baud/DEBUG_MODE/frame.", file=sys.stderr)
        return 1

    rtts.sort()
    n = len(rtts)
    def pct(p: float) -> float:
        return rtts[min(n - 1, int(n * p))]

    elapsed = time.perf_counter() - t_start
    tx_bytes = n * args.size
    total_bytes = tx_bytes + recv_bytes

    print("\n=== RESULT ===")
    print(f"received : {n}/{args.count}")
    print(f"lost     : {lost} ({lost / args.count * 100:.2f}%)")
    print(f"elapsed  : {elapsed:.3f} s")
    print(f"tx       : {tx_bytes} bytes -> {tx_bytes / elapsed:.1f} B/s")
    print(f"rx       : {recv_bytes} bytes -> {recv_bytes / elapsed:.1f} B/s")
    print(f"total    : {total_bytes} bytes -> {total_bytes / elapsed:.1f} B/s "
          f"({total_bytes * 8 / elapsed / 1000:.2f} kbps)")
    print(f"rate     : {n / elapsed:.2f} frame/s")
    print(f"min      : {rtts[0]:.3f} ms")
    print(f"avg      : {statistics.mean(rtts):.3f} ms")
    print(f"p50      : {pct(0.50):.3f} ms")
    print(f"p95      : {pct(0.95):.3f} ms")
    print(f"p99      : {pct(0.99):.3f} ms")
    print(f"max      : {rtts[-1]:.3f} ms")
    return 0


if __name__ == "__main__":
    sys.exit(main())
