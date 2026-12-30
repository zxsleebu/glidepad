# MacBook Pro input experiment

Select the touchpad with `GLIDEPAD_DEVICE` and use adaptive acceleration. Set `GLIDEPAD_POINTER=mac-fast` in the compositor environment to try the pointer profile with regular Glidepad gestures. See [installation and rollback](../README.md#try-a-profile).

## Pointer modes

| `GLIDEPAD_POINTER` | What changes |
|---|---|
| `mac-fast` | Mac acceleration and time-based landing filtering. Trust a confirmed one-finger tap cancellation immediately. |
| `mac-contact` | Keep the time-based landing filter even after the tap recognizer releases motion. |
| `mac` | Fractional motion with the Mac acceleration curve alone. |
| `mac-steps` | Quantize motion first and use a fixed two-count margin after the first displacement. |

For a custom environment use `GLIDEPAD_POINTER` with `mac`, `mac-steps`, `mac-contact` or `mac-fast`. Independently enable `GLIDEPAD_GESTURES=mac` or `GLIDEPAD_TAPS=mac`. These options are read when a device is initialized.

Try slow diagonal lines, one-pixel corrections, moving away from a small button, a quick flick followed by a new slow touch, tapping and tap-drag. Check two-finger scroll onset, pinch with a late finger, pinch with translation and three-finger swipes. Margins can swallow small reversals. Compare with `mac` to isolate their effect.

On a synthetic Synaptics device, with tapping enabled and 0.4 mm of horizontal travel every 8 ms, the first nonzero cursor delta came at 16 ms for v0.1.3, `mac` and `mac-fast`, and 40 ms for `mac-contact`. Timing is relative to touchdown on this one input sequence. It excludes rendering. The real ELAN still needs a trial.

## Calibration

* The [MacBookPro18,3 export](https://github.com/davefano/omarchy-trackpad-plus/blob/34646090e7c516d8a3a801621767b2052f4d3858/tools/macos/profiles/MacBookPro18-3.json) is from macOS 15.7.9 (24G830). Its 400 counts/inch and 120 Hz are driver metadata. The contributor [measured 123.4 events/s](https://github.com/davefano/omarchy-trackpad-plus/blob/34646090e7c516d8a3a801621767b2052f4d3858/tools/macos/README.md). Physical counts/inch remain an assumption.
* The Linux speed slider maps linearly between three calibration points. Speeds −1, 0.15 and 1 map to Apple indices 0, 0.875 and 3. The middle setting reproduces the exported speed. It is a Glidepad convention. The ten sets of coefficients are interpolated in parameter space.
* By default one Mac point produces one Linux logical pixel. For equal physical travel, set `GLIDEPAD_MAC_PPI` to logical display width × 25.4 / display width in mm. The reference profile uses 1512 points across 301.21 mm. Valid PPI is 40–600. Absent or invalid values leave the scale at one. This setting is per device and cannot follow the cursor between displays.
* libinput equalizes X and Y resolution first. The filter uses the X resolution in units/mm before integer DPI rounding. For each nonzero displacement in 400 dpi counts, the speed estimate is the floored vector length times `min(1, 1/(120 × dt_seconds))`, clamped to at least 1/65536. A duplicate timestamp uses one nominal period. A new contact or backwards timestamp uses minimum gain. Elapsed time is measured between emitted displacements. The display refresh rate does not enter the calculation. A faster reporting pad can therefore feel slower at equal finger speed.
* For speed estimate v, x = 67v/400. At index 0.875 the first segment is `61604/65536 × x + x² + (9830/65536 × x)³`. Its tangent starts at 7. A square root with matching slope starts at 17. The output vector is the original displacement times `f(x) × 96/(67v)`, followed by display scaling. The stock velocity tracker stays warm for subsequent gestures. Its acceleration is never multiplied into this result.

See Apple's [event calculation](https://github.com/apple-oss-distributions/IOHIDFamily/blob/IOHIDFamily-2115.140.4/IOHIDEventSystemPlugIns/IOHIDAcceleration.cpp), [parametric curve](https://github.com/apple-oss-distributions/IOHIDFamily/blob/IOHIDFamily-2115.140.4/IOHIDEventSystemPlugIns/IOHIDAccelerationAlgorithm.cpp) and [pointer/scroll routing](https://github.com/apple-oss-distributions/IOHIDFamily/blob/IOHIDFamily-2115.140.4/IOHIDEventSystemPlugIns/IOHIDPointerScrollFilter.cpp).

## What the binary analysis established

The J314sAP kernel cache in the Apple 15.6.1 (24G90) restore image contains AppleMultitouchDriver. Its touch frame path queues data to a user client. The gesture routines examined here are in MultitouchHID in the 14.6.1 (23G93) BaseSystem ARM64e shared cache. These builds differ from the profile export. No Apple binary is bundled.

### Landing and motion

The parser type 1000 trackpad path uses 0.0635 mm/count. The built-in flag passes from `MTDeviceIsBuiltIn` through the parser and path states to `initPathFilterParams` (0x19b443ae4). This selects 0.16891 mm, about 2.66 counts. The external branch selects 0.127 mm. The built-in timing preset uses 48 and 312 ms. The 20 and 60 ms pair belongs to a mouse branch.

Before sliding, `computeDebounceTimeInstability` uses the greater of two decaying ramps, max(0, 1 − age/48 ms) and 0.2 × max(0, 1 − age/312 ms). Each axis can absorb up to 0.8 mm multiplied by instability per report. The remaining displacement goes through per-axis hysteresis. Crossing the radius yields an integer displacement, with a minimum step when truncation would repeat the previous value. The separate axis integrator truncates toward zero and retains a signed remainder.

Glidepad observes single-finger history while tapping is undecided. It rebases the grid on the moving center to keep both directions symmetric. The margin retains fractional travel and never replays the absorbed landing drift. Sliding clears the timing penalty. A new contact, history reset, finger-count change or gap over 100 ms drops the old margin. Existing libinput hysteresis takes precedence to avoid stacking dead zones. In `mac-fast` a confirmed movement during an undecided single tap sends just the current frame and skips the remaining landing penalty. This shortcut and grid origin are Linux adaptations. No synthesized motion is sent at rest.

### Gesture and tap boundaries

* `GLIDEPAD_GESTURES=mac` compares translation to radial and rotational motion before a two-finger gesture locks. `computeTrackpadDominanceWeights` (0x19b40ea38) and `clipMotionToDominantAxes` (0x19b40ebfc) use a 30 ms exponential average, including a separate average of translation speed. For two ordinary fingers the weight grows linearly from 0.45 to 1.45 between 35 and 55 mm. Convergence toward the palm reduces the scale weight. Glidepad estimates speeds from adjacent positions and uses this only to resolve ambiguous fan-out with a positive direction cosine below 0.5. Parallel motion, opposed pinches, the scroll lock and pinch translation stay on the release path. A narrow, translated pinch can become scroll in this experiment.
* The same flag weights confirmed three-finger swipe updates by 0.5 plus damped speed, using an 8 ms half-life, a 1 mm/s dead zone and a reset over 25 ms. See `updateDampedVelocity` (0x19b418778) and `extractFastestFingerTranslation` (0x19b40e3f4). Recognition, three-finger drag and finger-count transitions keep their existing paths.
* `GLIDEPAD_TAPS=mac` rejects isolated first taps of 20 ms or less at release. The other Linux timers remain in force. [Contact models](../tools/contact/README.md) cover additional timing, motion budget, predicted edge lifts, resting thumbs and preclassified palms. Apple hand identity and strength calibration remain unknown. The measured palm and finger ranges overlap. The live path keeps libinput palm rejection and Glidepad's existing thumb policy.
* The [momentum reference](momentum.md) reproduces launch, decay and interpolation offline. Injecting another inertial stream in libinput could double application momentum. The two-finger hold remains at 20 ms. Pinch events already carry scale and center translation. Visible pan depends on niri and the application, including [Chromium's viewport](https://github.com/chromium/chromium/blob/main/cc/layers/viewport.cc). These tests exclude target attraction, display latency, haptics, animation and sensor firmware.

## Reproduction

`nix build -L` applies the patch to libinput 1.31.3 and runs the synthetic C cases. For the optional offline checks, start with a writable copy of that upstream source and run the following from the project directory.

```sh
patch -d /path/to/libinput -p1 --fuzz=0 < glidepad.patch
python3 tests/run.py /path/to/libinput
python3 tests/test_momentum.py
python3 tools/contact/verify.py /path/to/dyld_shared_cache_arm64e
python3 tools/verify-mac.py /path/to/libinput --reference /path/to/omarchy-trackpad-plus
python3 tools/verify-mac.py /path/to/libinput --cache /path/to/dyld_shared_cache_arm64e
```

The reference check imports the pinned [Trackpad Plus model](https://github.com/davefano/omarchy-trackpad-plus/blob/34646090e7c516d8a3a801621767b2052f4d3858/pointer_profiles.py) from a trusted local checkout. Cache checks require Python with Unicorn (tested with 2.1.4) and the 23G93 BaseSystem ARM64e cache. Both verify the MultitouchHID text hash before emulation. The pointer and gesture harness checks 5,000 cases each for hysteresis, axis remainders, landing weights and center movements, 10,000 two-finger decisions, 4,500 swipe velocities and 1,500 three-finger translations. The external acceleration model covers 101,000 events. These verify isolated calculations on synthetic input. No Apple binary is bundled.

## Comparing physical traces

On Linux, build a 30-second foreground probe. Replace the example ID and 96 PPI with your own values. Choose the touchpad event node from `/proc/bus/input/devices`. It must be readable by the invoking user. The separate libinput context uses tap-to-click and speed 0.15. It does not configure niri or grab input.

```sh
nix build --impure -f tools/measure.nix -o result-measure
env GLIDEPAD_DEVICE=1234:abcd GLIDEPAD_POINTER=mac GLIDEPAD_MAC_PPI=96 \
  ./result-measure/bin/measure /dev/input/eventN > linux.csv
python3 tools/compare.py linux.csv
```

Rows contain relative time in microseconds, unaccelerated X/Y in millimetres and output X/Y in logical pixels. Repeat with `GLIDEPAD_POINTER=1` or `mac-steps` for comparison. On macOS use the pinned [foreground AppKit probe](https://github.com/davefano/omarchy-trackpad-plus/blob/34646090e7c516d8a3a801621767b2052f4d3858/tools/macos/probe.swift) on the reference display and tracking speed. From that checkout run `swiftc -O tools/macos/probe.swift -o trackpad-probe` and `./trackpad-probe mac.csv`. The Mac probe records absolute cursor and touch positions too. Keep recordings private. The tools do not upload them.

Use single-finger strokes across the center, avoiding edges, at several speeds. Include slow reversals, diagonals and fresh starts. Run `python3 tools/compare.py linux.csv mac.csv` locally. The report groups seven-event windows by finger speed and shows median physical travel gain. It skips display clipping on Mac and gaps of 30 ms or more. The reported cadence is the reciprocal of the median moving-event interval. It does not measure sensor polling rate or touch-to-photon latency.
