"""Summarize one-finger strokes from measure.c or the Trackpad Plus Mac probe."""

import argparse
import csv
from math import hypot, isfinite
from pathlib import Path
from statistics import median


def events(path, ppi):
    previous = bounds = None
    with path.open(newline="") as stream:
        for row in csv.reader(stream):
            if not row:
                continue
            if row[0] == "# global_bounds":
                bounds = list(map(float, row[1:5]))
            elif row[0] == "L":
                time, dx, dy, x, y = map(float, row[1:])
                yield time / 1e6, hypot(dx, dy), hypot(x, y) * 25.4 / ppi
            elif row[0] == "P":
                if not bounds:
                    raise ValueError("Missing Mac display bounds")
                time, _, x, y = map(float, row[1:5])
                dx, dy = map(float, row[9:11])
                # Cursor clipping invalidates a location difference at either end.
                left, top, right, bottom = bounds
                if not (left + 1 < x < right - 1 and top + 1 < y < bottom - 1):
                    previous = None
                    yield time, 0, 0
                    continue
                moved = hypot(x - previous[0], y - previous[1]) if previous else 0
                yield time, hypot(dx, dy) * 25.4 / 400 if previous else 0, moved * 301.21 / 1512
                previous = x, y


def summarize(rows):
    # Seven events give a short window that includes carried sub-counts.
    window, periods = [], []
    bands = {v: [] for v in (0, 5, 15, 50, 150, 300, 600)}
    previous = None
    for time, distance, moved in rows:
        if not all(map(isfinite, (time, distance, moved))):
            raise ValueError("Non-finite measurement")
        dt = time - previous if previous is not None else 0
        previous = time
        if not (0 < dt < .030 and distance > 0):
            window.clear()
            continue
        periods.append(dt)
        window.append((dt, distance, moved))
        if len(window) == 7:
            seconds, mm, screen = map(sum, zip(*window))
            band = max(v for v in bands if v <= mm / seconds)
            bands[band].append(screen / mm)
            window.pop(0)
    if not any(bands.values()):
        raise ValueError("No continuous pointer strokes found")
    return 1 / median(periods), bands


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path)
    parser.add_argument("--ppi", type=float, default=96.0,
                        help="Linux logical pixels per inch (default 96)")
    args = parser.parse_args()
    if not 40 <= args.ppi <= 600:
        parser.error("Expected --ppi in [40, 600]")
    for path in args.files:
        try:
            rate, bands = summarize(events(path, args.ppi))
        except (ValueError, OSError) as exc:
            parser.error(f"{path}: {exc}")
        print(f"{path}  median cadence {rate:.1f} Hz")
        print("  finger mm/s    median screen mm/mm   windows")
        for low, values in bands.items():
            if values:
                print(f"  {low:>5}+         {median(values):>8.3f}           {len(values):>6}")


if __name__ == "__main__":
    main()
