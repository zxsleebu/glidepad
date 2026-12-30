"""Verify exclusive access lifecycle with synthetic metadata and ioctl stubs."""

from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch, call

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from touchpad import EVIOCGID, EVIOCGRAB, EVIOCGKEY, Touchpad


class TouchpadTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        raw = Path(folder.name)
        device = raw / "input/input10"
        (device / "capabilities").mkdir(parents=True)
        (device / "name").write_text("ELAN1200:00 04F3:309F Touchpad")
        (device / "capabilities/abs").write_text("2e0800000000003")
        self.device = device
        self.enterContext(patch("touchpad.os.set_inheritable"))
        self.enterContext(patch("touchpad.sys_device", side_effect=[device, raw]))
        self.io = self.enterContext(patch("touchpad.fcntl.ioctl", side_effect=self.ioctl))
        self.keys = 0

    def ioctl(self, fd, cmd, arg):
        self.assertEqual(fd, 4)
        if cmd == EVIOCGID:
            return struct.pack("HHHH", 0x18, 0x04f3, 0x309f, 0x100)
        if cmd == EVIOCGKEY:
            return self.keys.to_bytes(64, "little")
        self.assertEqual(cmd, EVIOCGRAB)

    def test_exclusive_only_after_lift(self):
        pad = Touchpad(3, 4)
        for key in (0x110, 0x14a):
            self.keys = 1 << key
            self.assertFalse(pad.acquire())
        self.keys = 0
        self.assertTrue(pad.acquire())
        pad.release()
        pad.release()
        self.assertEqual([args for args in self.io.call_args_list if args.args[1] == EVIOCGRAB],
                         [call(4, EVIOCGRAB, 1), call(4, EVIOCGRAB, 0)])

    def test_reject_mouse(self):
        (self.device / "name").write_text("ELAN1200:00 04F3:309F Mouse")
        with self.assertRaises(ValueError):
            Touchpad(3, 4)

    def test_release_fallback(self):
        pad = Touchpad(3, 4)
        pad.acquire()
        self.io.side_effect = OSError("disconnected")
        with patch("touchpad.os.close") as close:
            pad.release()
            close.assert_called_once_with(4)
        self.assertFalse(pad.held)


if __name__ == "__main__":
    unittest.main()
