# Scroll momentum reference

Run `python3 tests/test_momentum.py` from the repository root. To replay one
already recognized scroll ending in a lift, run

```sh
printf 'dt_ms,dx,dy\n8,0,-12\n8,0,-18\n' > /tmp/scroll.csv
python3 tools/momentum.py --hz 80 /tmp/scroll.csv
```

The example launches with seed (0, 15) and produces (0, 23) at 12.5 ms.
The CSV supplies **signed integer MTEventMickeys per sample**, before HID
scroll acceleration. Keep zero samples. Linux evdev counts, libinput scroll
values, AppKit points and browser pixels all require separate calibration.
Optional columns `age_ms` and `gap_ms` give the age of the reference contact
and the gap since the chord timestamp. They default to cumulative time and
the last sample interval respectively. `--hz` specifies the timer rate
(60–500 Hz, default 60). The laptop's display refresh rate alone does not
establish this value.

The output includes every modeled timer tick, even quiet ticks. The callback
skips interior all-zero events on dispatch. The last pause marker is reported
separately. The replay assumes that the upstream gesture state allows a launch.
It cannot decide why a real scroll stopped, model a new touch cancelling the
timer, reproduce scheduler jitter or predict an application's inertia. No
events are injected. Wayland applications may already provide their own tail.

## What was measured

The reference was the arm64e BaseSystem dyld shared cache in Apple's
[macOS 14.6.1 (23G93) restore image](https://updates.cdn-apple.com/2024SummerFCS/fullrestores/062-52859/932E0A8F-6644-4759-82DA-F8FA8DEA806A/UniversalMac_14.6.1_23G93_Restore.ipsw).
The MultitouchHID plug-in of AppleMultitouchDriver has a 0x5c000-byte
`__TEXT` segment at 0x19b407000 with SHA-256
`05fadd7912c802bf5cf4d64f449043fe32ed75c7440c8f957252c65f7a4561ea`.
These offsets are relative to that segment.

- `MTChordIntegrating` at +0x20d30 and +0x20e3c maintains scalar speed,
  long-term direction and a faster velocity estimate. Weights depend on
  elapsed time relative to 8 ms. A 400 ms ramp reduces the response to
  acceleration as contact ages. A stale chord timestamp over 100 ms old
  clears history. A component opposing the current delta is cleared.
- +0x210c8 marks pauses when the filtered vector becomes small or the
  direction reverses by more than 120 degrees with sufficient motion.
  +0x211ac selects one of two pause windows, initialized to 160 and 120 ms.
  The caller chooses the branch based on chord state. Only the ordinary
  3.5-weight pause marker is modeled here.
- +0x211ec for scroll action 0x46 requires a magnitude of at least five,
  negates and truncates both components, suppresses the smaller component
  when the ratio strictly exceeds 3:1 and checks magnitude again. A new
  launch must be more than 50 ms after the preceding one. This gate
  applies only at lift and says nothing about axis locking during contact.
- `MTTrackpadEventDispatcher` at +0x24ed0, +0x24cdc and +0x25968 generates
  a 60 Hz curve. Each tick decays both axes by the same speed-dependent
  factor before scaling by frame interval divided by sample interval.
  Intervals outside 1–100 ms use 10 ms. Below one unit on both axes,
  fractional remainders accumulate. Both components below half a unit
  or a 2.2 s budget end the base curve.
- +0x25578, +0x25d70, +0x26308 and +0x25c7c optionally interpolate the
  fast section, space out the last units and sort the uninterrupted
  leading deltas. +0x25678 switches back to the base curve when both
  scaled speeds fall to 320 units/s or less. A partial tick aligns the
  two timelines. A slow launch skips interpolation altogether.

The Python implementation was compared locally with isolated ARM64 routines
in Unicorn. Seeded synthetic checks matched 1,500 filter steps and normal
pause flags, 500 launch decisions, 250 native curves, 220 pairs of native
and interpolated curves and 86 callback sequences. External math, memory,
ascending integer sort, timer and event services were supplied by the
harness. Callback comparisons sampled both deltas and the binary32 interval
before dispatch. The tests retain numeric samples and digests of the
little-endian `float32, int32, int32` tick records. No firmware, emulator,
Apple code or hardware is needed to run them. This establishes agreement
for those fixtures on one build. Real contact timing and device-specific
settings still need hardware traces.
