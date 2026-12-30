"""Compare isolated contact models with a local 23G93 BaseSystem cache."""

import argparse
import ctypes as ct
import hashlib
import random
import struct
import subprocess
import tempfile
from pathlib import Path

import unicorn as uc
from unicorn import arm64_const as arm

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("cache", type=Path)
args = parser.parse_args()
if not __debug__:
    parser.error("Verification requires Python assertions")
with args.cache.open("rb") as cache:
    cache.seek(0x1B407000)
    text = cache.read(0x5C000)
    cache.seek(0x28987000)
    timing = cache.read(0x1000)
assert (
    hashlib.sha256(text).hexdigest()
    == "05fadd7912c802bf5cf4d64f449043fe32ed75c7440c8f957252c65f7a4561ea"
)
cpu = uc.Uc(uc.UC_ARCH_ARM64, uc.UC_MODE_ARM)
cpu.mem_map(0x19B407000, len(text))
cpu.mem_write(0x19B407000, text)
cpu.mem_map(0x1AA987000, 4096)
cpu.mem_write(0x1AA987000, timing)
cpu.mem_map(0x10000, 0x10000)
with tempfile.TemporaryDirectory() as tmp:
    lib = Path(tmp) / "contact.so"
    source = Path(__file__).with_name("contact.c")
    subprocess.run(
        [
            "cc",
            "-std=c11",
            "-O2",
            "-ffp-contract=off",
            "-shared",
            "-fPIC",
            "-o",
            lib,
            source,
            "-lm",
        ],
        check=True,
    )
    model = ct.CDLL(str(lib))
F, D, B, I = ct.c_float, ct.c_double, ct.c_bool, ct.c_int
for name, args, out in [
    ("thumb_budget", [F, F, F], F),
    ("thumb_release", [F, F], B),
    ("thumb_rest", [D, D, F, B], B),
    ("tap_excess", [I, I], B),
    ("tap_gate", [D, D, D, B, B, F, F], B),
]:
    fn = getattr(model, "glidepad_mac_" + name)
    fn.argtypes = args
    fn.restype = out


def put(p, f, *v):
    cpu.mem_write(p, struct.pack("<" + f, *v))


def get(p, f):
    return struct.unpack("<" + f, cpu.mem_read(p, struct.calcsize("<" + f)))[0]


def run(start, stop, *args):
    for i, x in enumerate(args):
        cpu.reg_write(arm.UC_ARM64_REG_X0 + i, x)
    cpu.reg_write(arm.UC_ARM64_REG_SP, 0x1F000)
    cpu.reg_write(arm.UC_ARM64_REG_LR, stop)
    cpu.emu_start(start, stop, count=2000)
    assert cpu.reg_read(arm.UC_ARM64_REG_PC) == stop


rng = random.Random(236)
states = 0x10000
paths = 0x12000
path = paths + 0x248
put(states + 0x118, "Q", paths)
put(states + 0x1C8, "I", 1)
put(path + 0x2C, "I", 4)
for i in range(5000):
    x, y, a, b = [rng.randint(-64, 64) / 16 for _ in range(4)]
    prev = rng.uniform(0, 8)
    put(path + 0x5C, "ff", x, y)
    put(path + 0xBC, "ff", a, b)
    put(states + 0x1E8, "f", prev)
    run(0x19B413E38, 0x19B413E7C, states)
    actual = get(states + 0x1E8, "f")
    expected = model.glidepad_mac_thumb_budget(prev, x - a, y - b)
    assert actual == expected, (actual, expected)
    mm = rng.choice([actual, 0, 8.0])
    symm = rng.choice([rng.random(), 0.87, 0.88])
    put(states + 0x1E8, "f", mm)
    put(path + 0x23A, "B", 1)
    put(path + 0x244, "f", symm)
    run(0x19B413E80, 0x1FF00, states)
    run(0x19B413F94, 0x1FF00, states)
    assert (not get(path + 0x23A, "B")) == model.glidepad_mac_thumb_release(mm, symm)
    age = rng.choice([rng.random(), 0.25, 0.251])
    quiet = rng.choice([rng.random(), 0.02, 0.021])
    inhibited = rng.randint(0, 1)
    put(path + 0x23A, "B", 0)
    put(path + 0xE8, "d", -age)
    put(states + 0x200, "d", -quiet)
    put(states + 0x1EC, "B", inhibited)
    run(0x19B413BAC, 0x1FF00, states, 1)
    assert get(path + 0x23A, "B") == model.glidepad_mac_thumb_rest(
        age, quiet, mm, inhibited
    )
print("5000 HRT distance, release and qualifying-candidate assignment checks passed")
obj, stats, motion = 0x18000, 0x19000, 0x1A000
put(obj + 0x410, "I", 1)
put(obj + 0x278, "I", 1)
put(obj + 0x2A0, "B", 1)
for n in range(6):
    for m in range(20):
        put(obj + 0x2B8, "I", m)
        put(stats + 0xBA, "B", n)
        # Stop just before the tail call to nullify.
        put(obj + 0x4E8, "d", -1)
        run(0x19B4488E4, 0x19B448984, obj, stats, motion)
        assert (get(obj + 0x4E8, "d") == 0) == model.glidepad_mac_tap_excess(m, n)
print("120 tap excess checks passed")
put(stats + 0xBA, "B", 0)


# Inject fixed clock input for the two external time reports.
def clock(cpu, addr, size, data):
    cpu.reg_write(arm.UC_ARM64_REG_D0, 0x3FF0000000000000)
    cpu.reg_write(arm.UC_ARM64_REG_PC, cpu.reg_read(arm.UC_ARM64_REG_LR))


cpu.hook_add(uc.UC_HOOK_CODE, clock, begin=0x19B4573F0, end=0x19B4573F0)
run(0x19B443EB4, 0x1FF00, obj + 0x170, 1000)
for i in range(5000):
    age, approach, subset = [
        rng.choice([rng.random() / 4, 0.02, 0.125, 0.25, 0.01]) for j in range(3)
    ]
    bypass, guard = rng.randint(0, 1), rng.randint(0, 1)
    strength, speed = rng.choice([0.6, 0.61, 0.8]), rng.choice([80, 81, 10])
    put(obj + 0x190, "B", guard)
    put(stats + 8, "d", age)
    put(stats + 0x48, "dd", -approach, 0)
    put(stats + 0x108, "d", age - subset)
    put(stats + 0xCC, "f", strength)
    put(motion + 0xF4, "f", speed)
    run(0x19B448AA4, 0x19B448BE0, obj, stats, motion, bypass)
    expected = model.glidepad_mac_tap_gate(
        age, approach, age - (age - subset), bypass, guard, strength, speed
    )
    assert cpu.reg_read(arm.UC_ARM64_REG_W0) == expected, (
        age,
        approach,
        subset,
        bypass,
        guard,
        strength,
        speed,
        expected,
    )
print("5000 tap gate checks passed (other gates neutral, external clock fixed)")

fn = model.glidepad_mac_lift_near_edge
fn.argtypes = [F] * 9 + [D]
fn.restype = B
surface = 0x1B000
put(path + 0x2C, "I", 5)
put(path + 0x8C, "II", 4, 2)
put(path + 0x236, "B", 0)
put(surface + 0x10, "ffff", 128, 80, 2560, 1600)
for i in range(5000):
    x = rng.randint(0, 2560)
    y = rng.randint(0, 1600)
    vx = rng.randint(-5120, 5120)
    vy = rng.randint(-3200, 3200)
    speed = rng.randint(0, 200)
    dt = rng.choice([0.004, 0.008, 0.012, 0.016, 0.02, 0.025])
    put(path + 0x98, "ffff", x, y, vx, vy)
    put(path + 0x208, "f", speed)
    cpu.reg_write(arm.UC_ARM64_REG_D0, struct.unpack("<Q", struct.pack("<d", dt))[0])
    run(0x19B417760, 0x19B417818, path, surface)
    expected = fn(x, y, vx, vy, 2560, 1600, 128, 80, speed, dt)
    assert cpu.reg_read(arm.UC_ARM64_REG_W0) == expected, (
        x,
        y,
        vx,
        vy,
        dt,
        speed,
        expected,
    )
print("5000 predicted edge-lift checks passed")

import math


def host_math(cpu, addr, size, data):
    def getd(j):
        return struct.unpack(
            "<d", struct.pack("<Q", cpu.reg_read(arm.UC_ARM64_REG_D0 + j))
        )[0]

    value = math.exp2(getd(0)) if addr == 0x19B457F50 else math.pow(getd(0), getd(1))
    cpu.reg_write(arm.UC_ARM64_REG_D0, struct.unpack("<Q", struct.pack("<d", value))[0])
    cpu.reg_write(arm.UC_ARM64_REG_PC, cpu.reg_read(arm.UC_ARM64_REG_LR))


for addr in (0x19B457F50, 0x19B458180):
    cpu.hook_add(uc.UC_HOOK_CODE, host_math, begin=addr, end=addr)
fn = model.glidepad_mac_tap_speed
fn.argtypes = [F, F, D]
fn.restype = F
for i in range(5000):
    dt = rng.choice(
        [0.001, 0.004, 0.008, 0.009, 0.012, 0.016, 0.025, 0.030, 0.125, 0.250]
    )
    last, speed = rng.uniform(0, 900), rng.uniform(0, 900)
    put(states + 8, "dd", dt, 0)
    put(states + 0x13C, "f", speed)
    put(motion + 0xF4, "f", last)
    run(0x19B40F094, 0x19B40F174, motion, states)
    expected = fn(last, speed, dt)
    actual = get(motion + 0xF4, "f")
    assert actual == expected, (last, speed, dt, actual, expected)
print("5000 low-pass fastest finger speed checks passed (host libm)")

fn = model.glidepad_mac_palm_rest
fn.argtypes = [B, B, I, I, I, I, F, F]
fn.restype = I
for i in range(5000):
    cpu.mem_write(states, bytes(0x7000))
    put(states + 0x118, "Q", paths)
    lt, rt = rng.randrange(2), rng.randrange(2)
    lp, rp, lf, rf = [rng.randrange(3) for _ in range(4)]
    ly, ry = lt * rng.randint(1, 8), rt * rng.randint(1, 8)

    def place(slot, ident, hand, y):
        if not ident:
            return
        p = paths + slot * 0x248
        put(p + 0x2C, "IIi", 4, ident, hand)
        put(p + 0x60, "f", y)

    place(1, lt, -1, ly)
    place(2, rt, 1, ry)
    for count, first, ident, hand in [
        (lp, 3, 6, -1),
        (rp, 5, 7, 1),
        (lf, 7, 2, -1),
        (rf, 9, 3, 1),
    ]:
        for j in range(count):
            place(first + j, ident, hand, 40)
    run(0x19B4135A0, 0x19B413A20, states)
    actual = get(path + 0x248 + 0x23A, "B") - get(path + 0x23A, "B")
    expected = fn(lt, rt, lp, rp, lf, rf, ly, ry)
    assert actual == expected, (lt, rt, lp, rp, lf, rf, ly, ry, actual, expected)
print("5000 fresh palm-side selection checks passed (preclassified paths)")
