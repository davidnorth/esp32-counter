#!/usr/bin/env python3
"""Read live lines from the ESP32 serial console, collapsing duplicate bursts.

The CP210x driver on this machine can hand back huge bursts of a duplicated
line. Reading continuously avoids most of it; consecutive identical lines are
collapsed here so a burst can never flood the terminal.

Usage: python3 tools/capture.py [seconds] [port]
"""
import os
import select
import sys
import termios
import time
import tty


def main():
    seconds = float(sys.argv[1]) if len(sys.argv) > 1 else 5.0
    port = sys.argv[2] if len(sys.argv) > 2 else "/dev/ttyUSB0"

    fd = os.open(port, os.O_RDONLY | os.O_NOCTTY | os.O_NONBLOCK)
    tty.setraw(fd)
    attrs = termios.tcgetattr(fd)
    attrs[4] = attrs[5] = termios.B115200
    termios.tcsetattr(fd, termios.TCSANOW, attrs)

    t0 = time.time()
    buf = b""
    lines = []  # (relative time, text)
    while time.time() - t0 < seconds:
        r, _, _ = select.select([fd], [], [], 0.1)
        if not r:
            continue
        try:
            chunk = os.read(fd, 4096)
        except BlockingIOError:
            continue
        buf += chunk
        while b"\n" in buf:
            raw, buf = buf.split(b"\n", 1)
            lines.append((time.time() - t0, raw.decode(errors="replace").strip()))
    os.close(fd)

    # Collapse runs of identical consecutive lines, e.g. "foo (x16809)".
    i = 0
    while i < len(lines):
        j = i
        while j + 1 < len(lines) and lines[j + 1][1] == lines[i][1]:
            j += 1
        count = j - i + 1
        suffix = f"  (x{count})" if count > 1 else ""
        print(f"{lines[i][0]:5.2f}  {lines[i][1]}{suffix}")
        i = j + 1


if __name__ == "__main__":
    main()
