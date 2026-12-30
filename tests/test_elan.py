"""Synthetic reports for the optional hardware diagnostic."""

import struct
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from elan import check_device


class ElanReports(unittest.TestCase):
    def test_descriptor_length(self):
        def ioctl(fd, command, buf):
            self.assertEqual(fd, 42)
            if command == 0x80084803:
                return struct.pack("IHH", 0x18, 0x04F3, 0x309F)
            if command == 0x80044801:
                return struct.pack("i", 356)
            self.assertEqual(command, 0x90044802)
            self.assertEqual(struct.unpack_from("I", buf)[0], 356)
            buf[208:216] = bytes.fromhex("09 c5 75 08 95 04 81 03")
            return 0

        with patch("elan.fcntl.ioctl", side_effect=ioctl):
            check_device(42)
