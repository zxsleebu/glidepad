"""Scoped Linux evdev grab for the verified ELAN touchpad paired with hidraw."""

import fcntl
import os
from pathlib import Path
import stat
import struct

# Linux x86-64 input.h. No evdev event stream is read.
EVIOCGID = 0x80084502
EVIOCGRAB = 0x40044590
EVIOCGKEY = 0x80404518  # 64 bytes, covering BTN_LEFT and BTN_TOUCH


def sys_device(fd):
    info = os.fstat(fd)
    if not stat.S_ISCHR(info.st_mode):
        raise ValueError("Ожидалось символьное устройство ELAN")
    dev = info.st_rdev
    return Path(f"/sys/dev/char/{os.major(dev)}:{os.minor(dev)}/device").resolve(strict=True)


class Touchpad:
    def __init__(self, raw, event):
        os.set_inheritable(event, False)
        device = sys_device(event)
        identity = struct.unpack("HHHH", fcntl.ioctl(event, EVIOCGID, bytes(8)))
        if (identity[:3] != (0x18, 0x04F3, 0x309F) or
                device.parent.parent != sys_device(raw) or
                (device / "name").read_text().strip() != "ELAN1200:00 04F3:309F Touchpad" or
                (device / "capabilities/abs").read_text().strip() != "2e0800000000003"):
            raise ValueError("Не подтверждено совпадение ELAN Touchpad и hidraw")
        self.fd = event
        self.held = False

    def busy(self):
        keys = fcntl.ioctl(self.fd, EVIOCGKEY, bytes(64))
        return any(keys[k // 8] & (1 << (k % 8)) for k in (0x110, 0x14a))

    def clicked(self):
        keys = fcntl.ioctl(self.fd, EVIOCGKEY, bytes(64))
        return bool(keys[0x110 // 8] & 1)

    def acquire(self):
        # Let the compositor see the end of the tap used to start this step.
        if self.busy():
            return False
        fcntl.ioctl(self.fd, EVIOCGRAB, 1)
        self.held = True
        return True

    def release(self):
        if self.held:
            self.held = False
            try:
                fcntl.ioctl(self.fd, EVIOCGRAB, 0)
            except OSError:
                # Closing the last reference also releases an exclusive grab.
                os.close(self.fd)
                self.fd = -1
