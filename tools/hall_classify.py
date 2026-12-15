#!/usr/bin/env python3
"""Classify the hall sensor board from a probe capture.

Usage:
    python3 tools/capture.py 12 > /tmp/hall.log      # with the probe sketch flashed
    python3 tools/hall_classify.py /tmp/hall.log

The probe sketch (src/main.cpp, HALL_SENSOR_MODE = HALL_PROBE) prints one line
every 200 ms:
    sensor: raw=2047 mv=1652 level=1

How the two candidate boards look on GPIO33:

KY-003 (A3144 switch, open-collector): output is either near 0 V (magnet present)
or pulled up to ~3.3 V by the ESP32 (no magnet). No in-between values. Idle HIGH.

KY-035 (49E linear): output idles near half the supply (~1.65 V with 3V3 power)
and swings up or down around it when a magnet passes. Values in the middle,
never parked at the rails; no pull-up plateau.

The verdict is a suggestion, not proof - the operator waves the magnet while
the capture runs. See README "Hall sensor" for the bench checks.
"""
import re
import statistics
import sys

LINE = re.compile(r"sensor:\s+raw=\s*(\d+)\s+mv=\s*(\d+)\s+level=(\d)")


def classify(raw, mv, lvl):
    n = len(raw)
    lo, hi = min(mv), max(mv)
    mean = statistics.mean(mv)
    spread = hi - lo
    highs = sum(1 for v in mv if v > 2800)
    lows = sum(1 for v in mv if v < 300)
    mids = n - highs - lows

    print(f"samples: {n}")
    print(f"mv: min={lo} max={hi} mean={mean:.0f} spread={spread}")
    print(f"raw: min={min(raw)} max={max(raw)}")
    print(f"level: high={lvl.count(1)} low={lvl.count(0)}")
    print(f"bands: low(<300mV)={lows} mid(300..2800mV)={mids} high(>2800mV)={highs}")

    if spread <= 50:
        return "no response seen (output flat) - check power/pins, or keep the magnet moving"
    if highs and lows and not mids:
        return "KY-003-style digital switch (open-collector: ~0 V or pulled-up ~3.3 V)"
    if mids > n // 2 and spread > 200:
        return "KY-035-style linear sensor (idles near mid-supply, swings with field)"
    if mids and spread > 200:
        return "likely linear sensor, but some rail samples - re-run while sweeping a magnet"
    return "ambiguous - see bands above; re-run while sweeping a magnet past the marked face"


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "/dev/stdin"
    raw, mv, lvl = [], [], []
    for line in open(path, errors="replace"):
        m = LINE.search(line)
        if m:
            raw.append(int(m.group(1)))
            mv.append(int(m.group(2)))
            lvl.append(int(m.group(3)))
    if len(raw) < 4:
        print(f"only {len(raw)} sample(s) parsed; is the probe sketch flashed and the log from tools/capture.py?")
        return 2
    print("verdict:", classify(raw, mv, lvl))
    return 0


if __name__ == "__main__":
    sys.exit(main())
