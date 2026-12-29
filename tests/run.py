"""Compile selected libinput 1.31.3 functions against synthetic touch fixtures."""

import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile


def extract(source, pattern):
    match = re.search(pattern, source, re.MULTILINE | re.DOTALL)
    if not match:
        raise SystemExit(f"Missing libinput declaration matching {pattern}")
    return match.group() + "\n"


def function(source, name):
    # Top-level closing braces in libinput start in column one.
    return extract(source, rf"^[\w *]+\n{name}\(.*?^}}")


def run(src, build):
    gestures = (src / "evdev-mt-touchpad-gestures.c").read_text()
    tapping = (src / "evdev-mt-touchpad-tap.c").read_text()
    accel = (src / "filter-touchpad.c").read_text()
    touchpad = (src / "evdev-mt-touchpad.h").read_text()
    coords = (src / "libinput-private.h").read_text()
    (build / "types.h").write_text(
        extract(touchpad, r"^enum tp_gesture_state \{.*?^};")
        + extract(touchpad, r"^enum tp_tap_state \{.*?^};")
        + extract(tapping, r"^#define DEFAULT_TAP_MOVE_THRESHOLD[^\n]*")
        + extract(accel, r"^#define TP_MAGIC_SLOWDOWN[^\n]*")
        + extract(gestures, r"^enum gesture_event \{.*?^};")
        + extract(coords, r"^enum directions \{.*?^};")
        + extract(gestures, r"^#define QUICK_GESTURE_HOLD_TIMEOUT.*?(?=^enum gesture_event)")
    )
    functions = [
        "tp_gesture_get_active_touches",
        "tp_gesture_is_quick_hold",
        "tp_gesture_use_hold_timer",
        "tp_gesture_set_hold_timer",
        "tp_gesture_handle_state_none",
        "tp_gesture_same_directions",
        "tp_gesture_mm_moved",
        "tp_gesture_get_direction",
        "tp_gesture_get_pinch_info",
        "tp_gesture_init_pinch",
        "tp_gesture_handle_state_pinch_start",
        "tp_gesture_handle_state_pinch",
        "tp_gesture_motion_vector",
        "tp_gesture_pair_cosine",
        "tp_gesture_pair_spread",
        "tp_gesture_trace_pair_direction",
        "tp_gesture_detect_tuned_3fg_swipe",
        "tp_gesture_detect_motion_gestures",
        "tp_gesture_is_pinch",
        "tp_gesture_scroll_is_pinch",
        "tp_gesture_handle_state_scroll_start",
        "tp_gesture_handle_state_scroll",
        "tp_gesture_finger_count_switch_timeout",
        "tp_gesture_debounce_finger_changes",
        "tp_gesture_refresh_pair",
        "tp_gesture_update_finger_state",
    ]
    (build / "gestures.h").write_text(
        function(coords, "xy_get_direction")
        + function(coords, "phys_get_direction")
        + function(coords, "length_in_mm")
        + function(coords, "device_float_delta")
        + function(tapping, "tp_tap_exceeds_motion_threshold")
        + function(accel, "touchpad_accel_profile_linear")
        + function(accel, "touchpad_accelerator_restart")
        + "".join(function(gestures, name) for name in functions)
    )
    harness = Path(__file__).with_name("gestures.c")
    binary = build / "gestures"
    subprocess.run(
        [os.environ.get("CC", "cc"), "-std=gnu11", "-Wall", "-Wextra",
         "-I", build, harness, "-lm", "-o", binary],
        check=True,
    )
    subprocess.run([binary], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="patched libinput source tree")
    with tempfile.TemporaryDirectory() as directory:
        run(parser.parse_args().source / "src", Path(directory))
