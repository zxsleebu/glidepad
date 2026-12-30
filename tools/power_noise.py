"""Count candidate power-noise bits in normal 309F reports. No packet storage."""
from dataclasses import dataclass, asdict
from datetime import datetime
import json
import os
from pathlib import Path
import tempfile

SECONDS = 12
STATIONS = ('smooth_station', 'problem_station')


@dataclass
class Counts:
    reports: int = 0
    other: int = 0
    h9_or: int = 0
    bit6: int = 0
    bit6_and_z50: int = 0
    multi: int = 0
    single: int = 0
    single_bit6: int = 0
    single_both: int = 0

    def feed(self, report):
        # HID ID at offset 0. Count flags even on degraded or extra contacts.
        if len(report) != 14 or report[0] != 4:
            self.other += 1
            return False
        self.reports += 1
        self.h9_or |= report[9]
        flag = bool(report[9] & 0x40)
        noise = flag and report[10] == 50
        self.bit6 += flag
        self.bit6_and_z50 += noise
        self.multi += report[8] > 1
        if report[1] & 3 == 3 and report[8] == 1 and not report[9] & 1:
            self.single += 1
            self.single_bit6 += flag
            self.single_both += noise
        return bool(report[1] & 2)


class Sample:
    seconds = SECONDS

    def __init__(self):
        self.counts = Counts()
        self.started = None
        self.wall = None
        self.active = set()

    def feed(self, packet, now):
        if self.started is None:
            if len(packet) != 14 or packet[0] != 4 or not packet[1] & 2:
                return
            self.started = now
            self.wall = datetime.now().astimezone().isoformat(timespec='seconds')
        elapsed = now - self.started
        if 0 <= elapsed < self.seconds and self.counts.feed(packet):
            self.active.add(int(elapsed))

    def result(self, index, feel, switched):
        return dict(station=STATIONS[index], feel=feel, start=self.wall,
                    seconds=self.seconds, active_seconds=len(self.active),
                    observed_unplug=switched, **asdict(self.counts))


class Cadence(Sample):
    """One timed run. Retain only the last point in RAM for equality checks."""
    seconds = 15

    def __init__(self):
        super().__init__()
        self.last = None
        self.bins = [dict(reports=0, single=0, moved=0, repeated=0, multi=0,
                          noise=0, scan_gaps=0, window_motion=0, window_exits=0)
                     for _ in range(self.seconds)]

    def window(self, now, event):
        if self.started is not None and 0 <= now - self.started < self.seconds:
            self.bins[int(now - self.started)][event] += 1

    def feed(self, packet, now):
        before = self.counts.single
        super().feed(packet, now)
        if (self.started is None or not 0 <= now - self.started < self.seconds
                or len(packet) != 14 or packet[0] != 4):
            return
        b = self.bins[int(now - self.started)]
        b['reports'] += 1
        b['multi'] += packet[8] > 1
        if self.counts.single == before:
            self.last = None
            return
        b['single'] += 1
        b['noise'] += bool(packet[9] & 64) and packet[10] == 50
        scan = int.from_bytes(packet[6:8], 'little')
        finger = packet[1] >> 4
        if self.last is not None and finger == self.last[0]:
            ticks = (scan - self.last[1]) & 65535
            b['scan_gaps'] += ticks > 100
            b['repeated' if packet[2:6] == self.last[2] else 'moved'] += 1
        self.last = finger, scan, packet[2:6]

    def result(self, index, feel, switched):
        self.last = None
        return dict(mode='cadence', feel=feel, start=self.wall, seconds=self.seconds,
                    active_seconds=len(self.active), per_second=self.bins, **asdict(self.counts))


def save(folder, rows):
    if folder is None:
        folder = Path(tempfile.mkdtemp(prefix='glidepad-noise-', dir=Path.home()))
    with tempfile.NamedTemporaryFile(mode='w', dir=folder, delete=False) as f:
        json.dump(dict(device='04f3:309f', samples=rows), f, indent=2)
    os.replace(f.name, folder / 'summary.json')
    return folder
