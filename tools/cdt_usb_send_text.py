#!/usr/bin/env python3
"""Gui mot chuoi UTF-8 toi CDT qua USB UART va nhan echo.

Vi du (cmd.exe):
  python tools\\cdt_usb_send_text.py -p COM4 -t "ĐHBKHN"
  python tools\\cdt_usb_send_text.py -p COM4 -t "ĐHBKHN" -c 0x2A
"""

import argparse
import codecs
import sys
import time

try:
    import serial
except ImportError:
    print("Thieu pyserial: pip install pyserial", file=sys.stderr)
    sys.exit(1)

USB_ECHO_TEXT = 0x2A
FRAME_SIZE = 512  # firmware buffer data[512]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("-p", "--port", required=True, help="Vi du COM4")
    ap.add_argument("-b", "--baud", type=int, default=115200)
    ap.add_argument("-t", "--text", required=True, help="Chuoi can gui")
    ap.add_argument("-c", "--cmd", type=int, default=USB_ECHO_TEXT)
    ap.add_argument("--size", type=int, default=FRAME_SIZE)
    args = ap.parse_args()

    if args.size > FRAME_SIZE:
        print(f"WARNING: size > {FRAME_SIZE} co the tran buffer firmware",
              file=sys.stderr)

    text = args.text
    if "\\u" in text:                       # cho phep \u0110 neu cmd sai font
        text = codecs.decode(text, "unicode_escape")
    payload = text.encode("utf-8")

    frame = (b"$USB " + bytes([args.cmd]) + b" " + payload + b" $END\n")
    if len(frame) > args.size:
        print("Chuoi qua dai cho frame", file=sys.stderr)
        return 1
    frame += b" " * (args.size - len(frame))

    prefix = b"$USB " + bytes([args.cmd])
    with serial.Serial(args.port, args.baud, timeout=0.1) as ser:
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        print(f"Gửi {len(payload)} bytes UTF-8, frame={args.size}")
        ser.write(frame)
        ser.flush()

        deadline = time.monotonic() + 2.0
        buf = bytearray()
        while time.monotonic() < deadline:
            if ser.in_waiting:
                buf.extend(ser.read(ser.in_waiting))
            if prefix in buf and b"$END\n" in buf[buf.find(prefix):]:
                break
            time.sleep(0.01)

    print("--- response ---")
    start = buf.find(prefix)
    if start < 0:
        print("Khong thay response. Raw:", bytes(buf).decode("utf-8", errors="ignore"))
        return 1
    end = buf.find(b"$END\n", start)
    if end < 0:
        print("Response chua day. Raw:", bytes(buf).decode("utf-8", errors="ignore"))
        return 1
    print(bytes(buf[start:end + 5]).decode("utf-8", errors="ignore"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
