"""Check ELAN1200 identity and report layout without sampling input."""

import argparse
import fcntl
import os
import struct
from pathlib import Path


def check_device(fd):
    # x86-64 HIDIOCGRAWINFO, HIDIOCGRDESCSIZE and HIDIOCGRDESC.
    info = fcntl.ioctl(fd, 0x80084803, bytes(8))
    if struct.unpack("IHH", info) != (0x18, 0x04F3, 0x309F):
        raise ValueError("Expected an I2C ELAN1200 04f3:309f")
    (size,) = struct.unpack("i", fcntl.ioctl(fd, 0x80044801, bytes(4)))
    if size != 356:
        raise ValueError(f"Unknown report descriptor size {size}")
    descriptor = bytearray(4100)
    struct.pack_into("I", descriptor, 0, size)
    fcntl.ioctl(fd, 0x90044802, descriptor)
    if bytes.fromhex("09 c5 75 08 95 04 81 03") not in descriptor[4 : 4 + size]:
        raise ValueError("Unknown report layout")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("device", type=Path, help="ELAN 04f3:309f hidraw node")
    args = parser.parse_args()
    fd = os.open(args.device, os.O_RDONLY | os.O_NONBLOCK | os.O_CLOEXEC)
    try:
        try:
            check_device(fd)
        except (ValueError, OSError) as exc:
            parser.error(str(exc))
        print("ELAN1200 device and 356-byte report descriptor verified")
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()
