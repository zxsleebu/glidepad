# Tap, edge and resting thumb models

These are isolated comparative models written for the ARM64e macOS 14.6.1
23G93 BaseSystem. The virtual addresses below belong to MultitouchHID in
the shared cache with text SHA-256
`05fadd7912c802bf5cf4d64f449043fe32ed75c7440c8f957252c65f7a4561ea`.
The verification script needs a local copy of that cache and Python
with Unicorn. No cache bytes are included in these files.

From the Glidepad directory run

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off -o /tmp/contact-test tools/contact/test.c -lm
/tmp/contact-test
python3 tools/contact/verify.py /path/to/dyld_shared_cache_arm64e
```

The seeded comparisons check 5,000 cases each for thumb displacement,
assignment and release, 120 tap-motion cases, and 5,000 cases each for
timing/strength, predicted edge lift, filtered speed and fresh palm-side
selection. They skip PAC function entry/exit when necessary and use a
fixed clock and host libm for external calls. Tests isolate branches
with synthetic valid state. They cannot establish the distribution of
real finger trajectories or the full gesture state machine.

## Tap detection

* MTParserPath::updatePathStageTimestamps 0x19b416e6c, MTHandStatistics::
  updateStatsWithFingerPath 0x19b40f974, updateSubsetStatsWithFingerPath
  0x19b40fb38, processHandState 0x19b40fd38. Stage 3/4 counts as active.
  Stats +0x48 and +0x50 are the tracked path's first appearance and
  touchdown respectively. +0xba counts active non-resting finger paths.
  +0xcc holds the peak signal. Apple strength is not an ELAN ABS pressure.
* MTChordCycling::tapHasValidTimingAndStrength 0x19b448aa0 reads the
  global timing defaults at 0x1aa9870e8. +0x30 is 250 ms, +0x38 is 20 ms,
  +0x68 is integer 10, +0xb0 is float 80. The default strength threshold
  is 0.6f from initChordCyclingParams 0x19b443eb4. For a built-in pad the
  valid contact age is strictly greater than 20 ms and less than 250 ms.
  Delay from first appearance to touchdown must be less than 125 ms.
  A second 250 ms check applies to subset age unless bypassed. The clock
  checks, chord identity, gesture exclusions and hand state must also
  pass. If a finger remains down, a qualifying edge lift or thumb lift can
  veto a tap. The C model isolates only the specified scalar predicates.
* The 20 ms flag traces from MTParser::MTParser 0x19b4101f4+0x84 through
  the MTDeviceIsBuiltIn stub 0x19b457700 (target 0x18c90fa3c). The result
  travels via x21 and x3 through MTPListGestureConfig to MTGestureConfig
  0x19b41aae8+0x9c, then x4 to the MTChordCycling constructor
  0x19b4484e8+0x48 which stores byte +0x190. The `GLIDEPAD_TAPS=mac` trial rejects
  short isolated single-finger releases at the existing tap release
  decision without delaying any other frame. Libinput has its own tap
  timer and shared drag state. Do not globally replace the timer.
* MTPathStatesBasic::updateFastestFingerSpeed 0x19b44f130 takes the
  maximum finger speed among qualifying contacts in stages 3 through 5.
  MTHandMotion::updateFastestFingerSpeed 0x19b40f090 smooths the maximum
  into two fields with previous sample weights exp2(-dt/0.008f) and
  pow(0.95f,dt/0.008f). The first field is compared to 80 at tap decision.
* MTSlideGesture::fireManipulativeGesture 0x19b41f8b4 adds the sum of
  absolute successfully sent integer mickeys over four axes, after
  quantization with residual. MTChordCycling::chk4excessTapMotion
  0x19b4488e4 cancels an active tap candidate at 10 mickeys or at 5 when
  stats +0xba >= 2. Some gesture codes cancel separately. This is not a
  raw contact displacement. Libinput filters pointer output while taps
  are undecided, so counting delivered libinput motion here would fail.
* MTParserPath::fingerLiftoffNearEdge 0x19b41775c extrapolates one frame
  using the last position and velocity. MTSurfaceDimensions::
  minDistanceToEdge_mm 0x19b420f04 compares all four edges in millimetres.
  The strict threshold is 1.2 + 3 * damped_speed_mm_s * dt_s. The damped
  speed from updateDampedVelocity 0x19b418778 differs from the tap speed.

## Resting thumb and palm classification

* MTParserPath::isThumbContact 0x19b417544 uses identity 1. isPalmContact
  0x19b4175a0 uses 6 through 11 and isPalmHeelContact 0x19b4175c8 uses
  6 or 7. These consult the previous identity on terminal stage 7.
  Hand assignment and identity have already been supplied to these tests.
* MTPathStates::tasksPrePixelatedPositions 0x19b41351c conditionally
  runs checkForRestingThumbFromPalmRestingHand 0x19b41359c and
  checkForLonelyHighRestingThumb 0x19b413a24. For fresh classified paths
  a thumb accompanied by one or more palm contacts, no ordinary finger
  on its own hand and a finger or thumb on the other hand can qualify.
  More palm contacts win. A tie favors the larger Y if strictly different.
  The model exercises the fresh branch only. A second branch handles
  already-resting contacts and changes in finger count.
* With exactly one ordinary finger, an eligible thumb with no palm on its
  hand can be assigned by assignLonelyHighRestingThumb 0x19b413bac.
  It requires age > 250 ms, no discounted travel and > 20 ms since the
  tracked lift. A spread of finger touchdowns < 20 ms inhibits this.
* tasksPostPixelatedPositions 0x19b413cfc inlines
  updateHRTDiscountedDisplacement_mm 0x19b413e34 when there are no
  ordinary fingers or no palm contacts. getHighRestingThumbDisplacement
  0x19b414588 measures Euclidean frame-to-frame path displacement in mm.
  Each such frame applies max(0, old + distance - 0.14f). The discount
  is per frame and depends on reporting rate. The budget is cleared on
  transition to zero ordinary fingers. breakOutOfRestingThumbForLargeDiscountedDisplacement
  0x19b413e80 releases above 8 mm. breakOutOfRestingThumbBasedOnSymmetry
  0x19b413f94 separately releases a high thumb above symmetry 0.87f.
  The ordinary resting-thumb branch checks 0.765f with another enable gate.
  rejectRestingThumbFromRestingHand 0x19b416e38 clears the high flag if
  identity changes to an ordinary non-thumb finger (2 through 5).
* None of these routines supplies a portable geometric or pressure
  threshold to replace ELAN palm detection. The upstream hand/identity
  classifier and its signal calibration have not been established here.
  Unconditional thumb suppression on a clickpad could steal the
  first finger of a fast scroll or pinch.
