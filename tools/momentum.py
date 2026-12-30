#!/usr/bin/env python3
"""Offline scroll momentum model in pre-acceleration MT event units."""

import argparse
import csv
from dataclasses import dataclass
import math
import struct
import sys


def _f(x):
    return struct.unpack("f", struct.pack("f", x))[0]


STEP = _f(0.008)
FRAME = _f(1 / 60)


def _length(vector):
    return _f(math.hypot(*vector))


def _dot(a, b):
    return _f(a[0] * b[0] + _f(a[1] * b[1]))


def _blend(old, sample, weight):
    return _f(weight * old + _f(_f(1 - weight) * sample))


def _round(x):
    return int(x + math.copysign(0.5, x))


@dataclass
class Estimator:
    """One already recognized scroll. Times are in seconds."""

    velocity: tuple = (0., 0.)
    direction: tuple = (0., 0.)
    speed: float = 0.

    def update(self, dx, dy, dt, age, dispatch_gap=0.):
        """Return the normal pause marker. A stationary sample has dx = dy = 0."""
        if not (math.isfinite(dt) and dt > 0 and math.isfinite(age)
                and math.isfinite(dispatch_gap) and dispatch_gap >= 0):
            raise ValueError("invalid sample interval, age or dispatch gap")
        if dispatch_gap > _f(0.1):
            self.velocity = self.direction = (0., 0.)
            self.speed = 0.

        delta = dx, dy
        size = _length(delta)
        power = dt / STEP
        weight = _f((0.8 if self.speed < 2 * size else 0.94) ** power)
        self.speed = _blend(self.speed, size, weight)
        weight = _f((0.9 if _length(self.direction) < 2 * size else 0.97) ** power)
        self.direction = tuple(_blend(h, d, weight) for h, d in zip(self.direction, delta))

        if _length(self.velocity) < size:
            ramp = min(1., max(0., _f(_f(age) / _f(0.4))))
            fast = _f(2 ** (-2 * power))
            weight = _f(fast + ramp * _f(_f(_f(0.8) ** power) - fast))
        else:
            weight = _f(_f(0.85) ** power)
        motion = tuple(_blend(v, d, weight) for v, d in zip(self.velocity, delta))
        self.velocity = tuple(0. if v * d < 0 else v for v, d in zip(motion, delta))

        threshold = max(1., _f(self.speed * 3.5))
        history = _length(self.direction)
        return (_dot(self.velocity, self.velocity) <= threshold or
                (_f(size * size) > threshold and _f(history * history) > threshold
                 and _f(_dot(self.direction, delta) / _f(size * history)) < -0.5))

    def launch(self, since_launch=math.inf):
        """Return a signed scroll seed if the velocity and cooldown gates pass."""
        if _dot(self.velocity, self.velocity) < 25 or since_launch <= 0.05:
            return None
        x, y = (-int(v) for v in self.velocity)
        if abs(x) > 3 * abs(y):
            y = 0
        elif abs(y) > 3 * abs(x):
            x = 0
        return (x, y) if x*x + y*y >= 25 else None


def _native(seed, sample_dt):
    scale = _f(FRAME / (sample_dt if 0.001 <= sample_dt <= 0.1 else 0.01))
    vector = seed
    carry = (0., 0.)
    remaining = 2.2
    frames = []
    switch = None
    while True:
        speed = _f(_length(vector) / FRAME)
        slow = max(0., _f(_f(250 - speed) / 250))
        decay = _f(_f(0.975 - 0.065 * slow) ** (FRAME / STEP))
        vector = tuple(_f(v * decay) for v in vector)
        scaled = tuple(_f(v * scale) for v in vector)
        peak = max(map(abs, scaled))
        if switch is None and _f(peak / FRAME) <= 320:
            switch = len(frames)
        if peak < 1:
            total = tuple(_f(s + c) for s, c in zip(scaled, carry))
            frames.append(tuple(map(int, total)))
            carry = tuple(_f(t - int(t)) for t in total)
        else:
            frames.append(tuple(map(_round, scaled)))
        if peak < 0.5 or remaining <= 0:
            return frames, switch
        remaining -= FRAME


def _tail(axis, minimum):
    result = []
    gap = longest = 0
    for v in axis:
        if v:
            longest = max(gap, longest)
            result.extend([0] * longest)
            result.append(v)
            gap = 0
        else:
            gap += 1
    if result and longest < minimum:
        result.extend([0] * minimum)
        result.append(1 if axis[0] > 0 else -1)
    return result


def _equalize(axes):
    length = max(map(len, axes))
    for axis in axes:
        axis.extend([0] * (length - len(axis)))


def _interpolate(axis, tick):
    count = int(_f(_f(len(axis) * FRAME) / tick))
    scale = _f(tick / FRAME)
    carry = 0.
    for j in range(count):
        index = _f(_f(j / (count - 1)) * (len(axis) - 1))
        i = int(index)
        u = index - i
        right = axis[min(i + 1, len(axis) - 1)]
        value = _f(axis[i] * _f(1 - u) + _f(right * u))
        carry = _f(carry + _f(value * scale))
        step = _round(carry)
        carry = _f(carry - step)
        yield step


def _curves(native, tick):
    axes = [_tail(axis, 3) for axis in zip(*native)]
    _equalize(axes)
    gap = _round(_f(_f(FRAME / tick) * 4)) - 1
    fast = [_tail(list(_interpolate(axis, tick)), gap) for axis in axes]
    _equalize(fast)
    for axis in fast:
        end = axis.index(0) if 0 in axis else len(axis)
        axis[:end] = sorted(axis[:end], reverse=axis[0] > 0)
    return list(zip(*axes)), list(zip(*fast))


def replay(seed, sample_dt, hz=60.):
    """Yield (interval seconds, dx, dy) for every timer tick including quiet ticks."""
    if not 60 <= hz <= 500:
        raise ValueError("dispatch rate must be in [60, 500] Hz")
    native, switch = _native(seed, sample_dt)
    if _f(hz) - 60 > _f(0.05) and switch != 0:
        tick = _f(1 / _f(hz))
        native, fast = _curves(native, tick)
        for i, delta in enumerate(fast):
            yield tick, *delta
            if switch is None or i + 1 == len(fast):
                continue
            boundary = _f((switch + 1) * FRAME)
            if _f((i + 2) * tick) >= boundary:
                bridge = _f(boundary - _f((i + 1) * tick))
                ratio = _f(bridge / FRAME)
                yield bridge, *(_round(_f(v * ratio)) for v in native[switch])
                native = native[switch + 1:]
                break
        else:
            return
    for delta in native:
        yield FRAME, *delta


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--hz", type=float, default=60, help="momentum dispatch rate")
    parser.add_argument("samples", type=argparse.FileType("r"),
                        help="CSV columns dt_ms,dx,dy with optional age_ms,gap_ms")
    args = parser.parse_args()
    state = Estimator()
    age = 0.
    dt = None
    try:
        for row in csv.DictReader(args.samples):
            dt = float(row["dt_ms"]) / 1000
            age = float(row["age_ms"]) / 1000 if "age_ms" in row else age + dt
            pause = state.update(int(row["dx"]), int(row["dy"]), dt, age,
                                 float(row.get("gap_ms", row["dt_ms"])) / 1000)
        if dt is None:
            parser.error("empty scroll")
        seed = state.launch()
        print(f"seed={seed} last_pause_marker={pause}", file=sys.stderr)
        output = csv.writer(sys.stdout)
        output.writerow(("elapsed_ms", "dx", "dy"))
        elapsed = 0.
        if seed:
            for interval, dx, dy in replay(seed, dt, args.hz):
                elapsed += interval
                output.writerow((f"{elapsed * 1000:.6f}", dx, dy))
    except (ValueError, KeyError, TypeError, OverflowError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
