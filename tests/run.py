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


def headers(src, build):
    gestures = (src / "evdev-mt-touchpad-gestures.c").read_text()
    dispatch = (src / "evdev-mt-touchpad.c").read_text()
    tapping = (src / "evdev-mt-touchpad-tap.c").read_text()
    accel = (src / "filter-touchpad.c").read_text()
    touchpad = (src / "evdev-mt-touchpad.h").read_text()
    coords = (src / "libinput-private.h").read_text()
    elan = "struct glidepad_noise {" in touchpad
    (build / "features-test.h").write_text("#define TEST_ELAN 1\n" if elan else "")
    hardware_types = ""
    hardware_tests = ""
    if elan:
        hardware_types = (
            extract(touchpad, r"^struct glidepad_elan_report \{.*?^};")
            + extract(touchpad, r"^struct glidepad_noise \{.*?^};")
        )
        hardware_tests = (
            function(dispatch, "tp_motion_history_offset")
            + function(dispatch, "tp_motion_history_reset")
            + function(dispatch, "tp_motion_history_push")
            + function(dispatch, "tp_detect_jumps")
            + function(dispatch, "glidepad_jump_return")
            + function(dispatch, "tp_get_delta").replace("tp_get_delta(", "history_delta(")
            + function(dispatch, "glidepad_elan_descriptor")
            + function(dispatch, "glidepad_elan_decode")
            + function(tapping, "tp_tap_dragging")
            + function(tapping, "tp_tap_dragging_or_double_tapping")
            + function(dispatch, "glidepad_noise_frame")
            + function(dispatch, "glidepad_noise_repeat")
            + function(gestures, "glidepad_noise_motion")
        )
    (build / "types.h").write_text(
        hardware_types
        + extract(touchpad, r"^struct glidepad_contact \{.*?^};")
        + extract(touchpad, r"^enum tp_gesture_state \{.*?^};")
        + extract(touchpad, r"^struct glidepad_pair \{.*?^};")
        + extract(tapping, r"^enum tap_event \{.*?^};")
        + extract(touchpad, r"^enum tp_tap_touch_state \{.*?^};")
        + extract(touchpad, r"^enum tp_tap_state \{.*?^};")
        + extract(tapping, r"^#define DEFAULT_TAP_MOVE_THRESHOLD[^\n]*")
        + extract(accel, r"^#define TP_MAGIC_SLOWDOWN[^\n]*")
        + extract(gestures, r"^enum gesture_event \{.*?^};")
        + extract(coords, r"^enum directions \{.*?^};")
        + extract(gestures, r"^#define QUICK_GESTURE_HOLD_TIMEOUT.*?(?=^enum gesture_event)")
    )
    (build / "mac-state.h").write_text(
        extract(accel, r"^struct glidepad_mac_state \{.*?^};")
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
        "glidepad_pair_weights",
        "glidepad_pair_translate",
        "tp_gesture_pair_translate",
        "glidepad_swipe_weight",
        "tp_gesture_swipe_delta",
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
        + function(tapping, "tp_tap_touch_handle_event")
        + function(tapping, "tp_tap_exceeds_motion_threshold")
        + hardware_tests
        + function(dispatch, "tp_glidepad_pointer_init")
        + function(accel, "glidepad_mac_curve")
        + function(accel, "glidepad_mac_event")
        + function(accel, "glidepad_mac_axis")
        + function(accel, "glidepad_mac_debounce")
        + function(accel, "glidepad_mac_pull")
        + function(accel, "glidepad_mac_contact_axis")
        + function(accel, "glidepad_mac_sample")
        + function(accel, "glidepad_mac_step")
        + function(accel, "glidepad_mac_motion")
        + function(accel, "accelerator_filter_touchpad")
        + function(accel, "touchpad_accel_profile_linear")
        + function(accel, "touchpad_accelerator_restart")
        + "".join(function(gestures, name) for name in functions)
    )


def run(src, build):
    headers(src, build)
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
