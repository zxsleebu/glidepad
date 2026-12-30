"""Optional offline checks against a local ARM64e cache and an external model."""

import argparse
import ctypes as ct
import hashlib
import importlib.util
import json
import math
import random
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True  # Keep bytecode out of the Nix test input.
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests"))
from run import extract, function


def bits(value):
    return struct.unpack("<Q", struct.pack("<d", value))[0]


class Pair(ct.Structure):
    _fields_ = [("x", ct.c_double), ("y", ct.c_double)]


def compile_model(source, build):
    accel = (source / "src/filter-touchpad.c").read_text()
    code = """#include <math.h>
#include <stddef.h>
#include <stdbool.h>
#define ARRAY_LENGTH(a) (sizeof(a) / sizeof((a)[0]))
struct normalized_coords { double x, y; };
"""
    for part in ("curve", "event", "axis", "step", "debounce", "pull"):
        code += function(accel, "glidepad_mac_" + part).removeprefix("static ")
    header = (source / "src/evdev-mt-touchpad.h").read_text()
    gestures = (source / "src/evdev-mt-touchpad-gestures.c").read_text()
    code += extract(header, r"^struct glidepad_pair \{.*?^};")
    for part in ("weights", "translate"):
        code += function(gestures, "glidepad_pair_" + part).removeprefix("static ")
    code += "struct phys_coords { double x, y; };\n"
    code += function(gestures, "glidepad_swipe_weight").removeprefix("static ")
    lib = build / "model.so"
    subprocess.run(
        ["cc", "-std=gnu11", "-shared", "-fPIC", "-o", lib, "-x", "c", "-", "-lm"],
        input=code,
        text=True,
        check=True,
    )
    model = ct.CDLL(str(lib))
    model.glidepad_mac_axis.argtypes = [ct.c_double] * 4
    model.glidepad_mac_axis.restype = ct.c_double
    model.glidepad_mac_step.argtypes = [
        ct.c_double,
        ct.c_void_p,
        ct.c_void_p,
        ct.c_double,
    ]
    model.glidepad_mac_step.restype = ct.c_double
    model.glidepad_mac_event.argtypes = [ct.c_double] * 4
    model.glidepad_mac_event.restype = Pair
    model.glidepad_mac_debounce.argtypes = [ct.c_double]
    model.glidepad_mac_debounce.restype = ct.c_float
    model.glidepad_mac_pull.argtypes = [ct.c_float] * 3
    model.glidepad_mac_pull.restype = ct.c_float
    model.glidepad_pair_weights.argtypes = [
        ct.c_void_p,
        ct.c_float,
        ct.c_void_p,
        ct.c_void_p,
    ]
    model.glidepad_pair_weights.restype = None
    model.glidepad_pair_translate.argtypes = [ct.c_void_p, ct.c_double] + [
        ct.c_float
    ] * 5
    model.glidepad_pair_translate.restype = ct.c_bool
    model.glidepad_swipe_weight.argtypes = [
        ct.POINTER(Pair),
        ct.c_float,
        ct.c_float,
        ct.c_double,
    ]
    model.glidepad_swipe_weight.restype = ct.c_float
    return model


def emulate(model, cache):
    import unicorn as uc
    from unicorn import arm64_const as arm

    # macOS 14.6.1 23G93 BaseSystem ARM64e cache only. Never run these
    # bytes on the host. Supply only synthetic inputs and scratch RAM.
    with cache.open("rb") as stream:
        stream.seek(0x1B407000)
        text = stream.read(0x5C000)
    if (
        hashlib.sha256(text).hexdigest()
        != "05fadd7912c802bf5cf4d64f449043fe32ed75c7440c8f957252c65f7a4561ea"
    ):
        raise ValueError("Unexpected MultitouchHID text segment")
    cpu = uc.Uc(uc.UC_ARCH_ARM64, uc.UC_MODE_ARM)
    cpu.mem_map(0x10000, 0x4000)
    cpu.reg_write(arm.UC_ARM64_REG_LR, 0x13000)
    cpu.mem_write(0x10000, text[0x1152C : 0x1152C + 0xBC])
    cpu.mem_write(0x10100, text[0x18184 : 0x18184 + 0x3C])
    rng = random.Random(310)
    for _ in range(5000):
        x, y, a, b, px, py, radius = (rng.randint(-150, 150) / 4 for _ in range(7))
        radius = abs(radius) / 4
        cpu.mem_write(0x11000, struct.pack("<ff", a, b))
        cpu.reg_write(arm.UC_ARM64_REG_X1, 0x11000)
        for i, value in enumerate((x, y, px, py, radius)):
            (value_bits,) = struct.unpack("<I", struct.pack("<f", value))
            cpu.reg_write(arm.UC_ARM64_REG_S0 + i, value_bits)
        cpu.emu_start(0x10000, 0x13000, count=80)
        actual = struct.unpack("<ff", cpu.mem_read(0x11000, 8))
        expected = (
            model.glidepad_mac_axis(x, a, px, radius),
            model.glidepad_mac_axis(y, b, py, radius),
        )
        if actual != expected:
            raise ValueError((actual, expected))
    print("5000 two-axis hysteresis cases passed")

    cpu.reg_write(arm.UC_ARM64_REG_X3, 0)
    cpu.mem_write(0x11024, struct.pack("<f", 1))
    for _ in range(5000):
        delta = rng.randint(-1000, 1000) / 64
        cpu.mem_write(0x11060, struct.pack("<f", delta))
        cpu.reg_write(arm.UC_ARM64_REG_X0, 0x11000)
        cpu.emu_start(0x10100, 0x13000, count=20)
        counts = ct.c_int32(cpu.reg_read(arm.UC_ARM64_REG_W0)).value
        (residual,) = struct.unpack("<f", cpu.mem_read(0x11060, 4))
        remainder, lag = ct.c_double(), ct.c_double()
        out = model.glidepad_mac_step(delta, ct.byref(remainder), ct.byref(lag), 0)
        if out != counts or residual != remainder.value:
            raise ValueError((delta, counts, residual, out, remainder.value))
    print("5000 unit-threshold and remainder cases passed")

    # Debounce and center movement, selecting the built-in trackpad parameters.
    cpu.mem_map(0x19B407000, len(text))
    cpu.mem_write(0x19B407000, text)
    cpu.mem_write(0x11200, struct.pack("<ff", 400 / 25.4, 0.8))
    cpu.mem_write(0x11254, struct.pack("<ff", 0.048, 0.312))
    cpu.reg_write(arm.UC_ARM64_REG_X1, 0x11200)
    cpu.reg_write(arm.UC_ARM64_REG_X2, 0x11300)
    cpu.reg_write(arm.UC_ARM64_REG_SP, 0x12F00)
    for i in range(5000):
        seconds = (
            rng.choice([0, 0.048, 0.312, 0.1]) if i < 10 else rng.uniform(-0.01, 0.4)
        )
        cpu.reg_write(arm.UC_ARM64_REG_X0, 0x11400)
        cpu.reg_write(arm.UC_ARM64_REG_D0, bits(seconds))
        # Skip pointer authentication instructions at entry and return.
        cpu.emu_start(0x19B417B64, 0x19B417C54, count=80)
        (actual,) = struct.unpack(
            "<f", struct.pack("<I", cpu.reg_read(arm.UC_ARM64_REG_S0))
        )
        weight = model.glidepad_mac_debounce(seconds)
        if actual != weight:
            raise ValueError((seconds, actual, weight))
        x, y, a, b = [rng.randint(-400, 400) / 8 for _ in range(4)]
        cpu.mem_write(0x11300, struct.pack("<ff", a, b))
        for j, v in enumerate([x, y, weight, weight]):
            cpu.reg_write(
                arm.UC_ARM64_REG_S0 + j, struct.unpack("<I", struct.pack("<f", v))[0]
            )
        cpu.emu_start(0x19B418204, 0x13000, count=80)
        actual = struct.unpack("<ff", cpu.mem_read(0x11300, 8))
        expected = (
            model.glidepad_mac_pull(x, a, weight),
            model.glidepad_mac_pull(y, b, weight),
        )
        if actual != expected:
            raise ValueError((actual, expected))
    print("5000 landing weights and 5000 center movements passed")

    # Supply the external exponential. Compare the signed components, speed,
    # weights and the selected dominant motion before gesture locking.
    base = 0x10000
    cpu.mem_write(base, bytes(0x1000))
    cpu.mem_write(base + 0x65, bytes([2]))
    cpu.mem_write(base + 0x90, struct.pack("<ffBB", 0.03, 4, 1, 1))
    start = 0x19B40EBFC
    maximum = 0
    rng.seed(599)
    for _ in range(10000):
        distance = rng.choice(
            [35, 55, 45, 20, 60] + [rng.uniform(1, 80) for i in range(7)]
        )
        dt = rng.choice([0.001, 0.008, 0.03, 0.1, 0.2, rng.uniform(0.001, 0.04)])
        state = (ct.c_float * 5)(
            *[rng.uniform(-750, 750) for i in range(4)], rng.uniform(0, 800)
        )
        cpu.mem_write(base + 0xE0, bytes(state))
        cpu.mem_write(base + 0x15C, struct.pack("<f", distance))
        for j, v in enumerate([base, 0x11000, 0x11004]):
            cpu.reg_write(arm.UC_ARM64_REG_X0 + j, v)
        cpu.reg_write(arm.UC_ARM64_REG_LR, 0x13000)
        cpu.emu_start(0x19B40EA38, 0x13000, count=125)
        scale, turn = ct.c_float(), ct.c_float()
        model.glidepad_pair_weights(state, distance, ct.byref(scale), ct.byref(turn))
        if struct.unpack("<ff", cpu.mem_read(0x11000, 8)) != (scale.value, turn.value):
            raise ValueError("weight mismatch")
        sample = [rng.uniform(-750, 750) for i in range(4)]
        cpu.mem_write(base + 0xC0, struct.pack("<8f", 1, 1, 1, 1, *sample))
        cpu.reg_write(arm.UC_ARM64_REG_X0, base)
        cpu.reg_write(arm.UC_ARM64_REG_X1, 0)
        cpu.reg_write(arm.UC_ARM64_REG_SP, 0x14000)
        cpu.reg_write(arm.UC_ARM64_REG_D0, bits(dt))
        cpu.emu_start(start + 4, start + 0x3C, count=50)
        (exponent,) = struct.unpack(
            "<d", struct.pack("<Q", cpu.reg_read(arm.UC_ARM64_REG_D0))
        )
        cpu.reg_write(arm.UC_ARM64_REG_D0, bits(math.exp(exponent)))
        cpu.emu_start(start + 0x40, start + 0x258, count=350)
        if cpu.reg_read(arm.UC_ARM64_REG_PC) != start + 0x258:
            raise ValueError("unexpected control flow")
        decision = model.glidepad_pair_translate(state, dt, distance, *sample)
        (selected,) = struct.unpack("<f", cpu.mem_read(base + 0xC0, 4))
        actual = struct.unpack("<5f", cpu.mem_read(base + 0xE0, 20))
        error = max(abs(a - b) for a, b in zip(state, actual))
        maximum = max(maximum, error)
        if decision != (selected == 1) or error > 0.00025:
            raise ValueError((decision, selected, list(state), actual))
    print(
        f"10000 pair weights and translation decisions passed, max speed error {maximum:.3g}"
    )

    # Stable contacts. Supply exp2 and hypotf at the system call sites.
    # Run both the damped-velocity update and the three-finger reduction.
    cpu.mem_map(0x14000, 0x3000)
    cpu.mem_write(base, bytes(0x3000))

    def store(addr, fmt, *values):
        cpu.mem_write(addr, struct.pack("<" + fmt, *values))

    def load(addr, fmt):
        return struct.unpack("<" + fmt, cpu.mem_read(addr, struct.calcsize("<" + fmt)))

    def float_bits(value):
        return struct.unpack("<I", struct.pack("<f", value))[0]

    def read_s(reg):
        return struct.unpack("<f", struct.pack("<I", cpu.reg_read(reg)))[0]

    def setup(*args):
        for j, v in enumerate(args):
            cpu.reg_write(arm.UC_ARM64_REG_X0 + j, v)
        cpu.reg_write(arm.UC_ARM64_REG_SP, 0x14000)

    store(0x12048, "f", 1)  # mm/s
    store(0x11118, "Q", 0x15000)
    store(base + 0xC, "3i", 1, 2, 3)
    store(base + 0x80, "i", 1000)
    store(base + 0x65, "B", 3)
    rng.seed(599)
    update, reduce = 0x19B418778, 0x19B40E3F4
    max_weight = max_delta = 0
    for i in range(1500):
        dt = rng.choice([0.001, 0.008, 0.025, 0.026, 0.1, rng.uniform(0.001, 0.04)])
        store(0x11008, "dd", dt, 0)
        sx = sy = total = 0
        for j in (1, 2, 3):
            path = 0x15000 + j * 0x248
            x, y = [ct.c_float(rng.uniform(-750, 750)).value for _ in range(2)]
            if i % 7 == 0:
                x, y = rng.choice([(0, 0), (0.5, 0), (1, 0), (2, 0)])
            velocity = Pair(
                *(ct.c_float(rng.uniform(-300, 300)).value for _ in range(2))
            )
            store(path + 0x200, "ff", velocity.x, velocity.y)
            store(path + 0x64, "ff", x, y)
            store(path + 0x1EC, "f", math.hypot(x, y))
            store(path + 0x2C, "ii", 4, j + 1)
            store(path + 0x1BC, "ff", x * dt, y * dt)
            setup(path, 0x11000, 0x12000)
            cpu.reg_write(arm.UC_ARM64_REG_S0, float_bits(1))
            cpu.emu_start(update + 4, update + 0xBC, count=75)
            (exponent,) = struct.unpack(
                "<d", struct.pack("<Q", cpu.reg_read(arm.UC_ARM64_REG_D0))
            )
            cpu.reg_write(arm.UC_ARM64_REG_D0, bits(2**exponent))
            cpu.emu_start(update + 0xC0, update + 0xF0, count=20)
            speed = math.hypot(read_s(arm.UC_ARM64_REG_S0), read_s(arm.UC_ARM64_REG_S1))
            cpu.reg_write(arm.UC_ARM64_REG_S0, float_bits(speed))
            cpu.emu_start(update + 0xF4, update + 0xF8, count=1)
            w = model.glidepad_swipe_weight(ct.byref(velocity), x, y, dt)
            vx, vy, s = load(path + 0x200, "fff")
            err = max(abs(vx - velocity.x), abs(vy - velocity.y), abs(s + 0.5 - w))
            if not err < 0.0003:
                raise ValueError((i, j, err))
            max_weight = max(max_weight, err)
            sx += w * x * dt
            sy += w * y * dt
            total += w
        setup(base, 0x11000)
        cpu.emu_start(reduce + 4, reduce + 0x118, count=380)
        dx, dy = load(base + 0xC0, "ff")
        err = max(abs(dx - sx / total), abs(dy - sy / total))
        if not err < 0.0001:
            raise ValueError((i, dx, dy, sx / total, sy / total))
        max_delta = max(max_delta, err)
    print(
        f"4500 swipe velocities and 1500 translations passed, "
        f"max velocity/weight error {max_weight:.3g}, max delta error {max_delta:.3g}"
    )


def reference(model, repo):
    module = repo / "pointer_profiles.py"
    if (
        hashlib.sha256(module.read_bytes()).hexdigest()
        != "e8a9d67d8f6df54f5451bdcc6fe02cba54abb3cd715a9fda3471885b94402fee"
    ):
        raise ValueError("Expected the documented pointer_profiles.py revision")
    spec = importlib.util.spec_from_file_location("reference", module)
    oracle = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(oracle)
    data = json.loads((repo / "tools/macos/profiles/MacBookPro18-3.json").read_text())
    rng = random.Random(310)
    maximum = 0
    for index in [i * 0.03 for i in range(100)] + [0.875]:
        data["tracking_speed"] = index
        curve = oracle.apple_function(oracle.apple_parameters(data))
        for _ in range(1000):
            dt = rng.choice([0, 2, 8, 8.33333, 12, 16, 20, 45, 95, 250, 1000])
            x, y = rng.uniform(-250, 250), rng.uniform(-250, 250)
            a, b = oracle.apple_event(curve, x, y, dt, data["driver"])
            out = model.glidepad_mac_event(x, y, dt * 1000, index)
            if not (abs(a - out.x) < 1e-10 and abs(b - out.y) < 1e-10):
                raise ValueError((index, x, y, dt, a, b, out.x, out.y))
            maximum = max(maximum, abs(a - out.x), abs(b - out.y))
    print(f"101000 events passed, max axis error {maximum:.3g} points")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="patched libinput source tree")
    parser.add_argument(
        "--cache", type=Path, help="23G93 BaseSystem dyld_shared_cache_arm64e"
    )
    parser.add_argument(
        "--reference", type=Path, help="local Trackpad Plus source tree"
    )
    args = parser.parse_args()
    if not (args.cache or args.reference):
        parser.error("Provide --cache or --reference")
    with tempfile.TemporaryDirectory() as directory:
        model = compile_model(args.source, Path(directory))
        if args.cache:
            emulate(model, args.cache)
        if args.reference:
            reference(model, args.reference)
