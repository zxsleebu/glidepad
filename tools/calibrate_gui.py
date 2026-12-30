"""Foreground ELAN noise and update-rate diagnostics."""

import argparse
import os
import sys

import gi

gi.require_version("Gtk", "4.0")
gi.require_version("Gdk", "4.0")
from gi.repository import Gio, GLib, Gtk

from elan import check_device
from noise_gui import NoiseWindow
from touchpad import Touchpad


STYLE = b"""
window { background: #0d1421; color: #f0f4fc; font: 14px sans-serif; }
.instruction { font-size: 17px; font-weight: bold; }
.muted { color: #afbdd0; }
.notice { color: #56e3bf; font-weight: bold; }
button { color: #f0f4fc; background: #26354a; background-image: none;
    border: none; border-radius: 9px; padding: 8px 16px; font-weight: bold; box-shadow: none; }
button:hover { background: #354961; }
button:disabled { opacity: 0.53; }
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--demo", action="store_true")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--cadence", action="store_true")
    mode.add_argument("--noise", action="store_true")
    args = parser.parse_args()
    if os.geteuid() == 0:
        sys.exit("Запусти bash tools/calibrate.sh без sudo.")
    fd = None if args.demo else 3
    pad = None
    try:
        if fd is not None:
            check_device(fd)
            pad = Touchpad(fd, 4)
            os.set_inheritable(fd, False)
            os.set_blocking(fd, False)
        app = Gtk.Application(application_id="org.glidepad.Calibration",
                              flags=Gio.ApplicationFlags.NON_UNIQUE)
        def activate(app):
            window = NoiseWindow(app, fd, pad, STYLE, cadence=args.cadence)
            if args.cadence:
                window.maximize()
            window.present()

        app.connect("activate", activate)
        return app.run([])
    except (ValueError, OSError) as exc:
        sys.exit(f"Не удалось открыть ELAN — {exc}")
    finally:
        if pad:
            pad.release()


if __name__ == "__main__":
    sys.exit(main())
