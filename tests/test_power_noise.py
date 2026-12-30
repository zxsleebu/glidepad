import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from power_noise import Counts, Sample, save


def packet(flags=0, z=25, n=1):
    return bytes([4, 3] + [88]*6 + [n, flags, z, 77, 88, 99])


class TestNoise(unittest.TestCase):
    def test_noise_signature(self):
        c = Counts()
        for report in [packet(), packet(0x40), packet(0, 50), packet(0x40, 50),
                       packet(0x41), packet(0x40, 50, 2), packet(0x20), bytes(14), b'']:
            c.feed(report)
        self.assertEqual((c.reports, c.other, c.h9_or), (7, 2, 0x61))
        self.assertEqual((c.bit6, c.bit6_and_z50), (4, 2))
        self.assertEqual((c.single, c.single_bit6, c.single_both), (5, 2, 1))
        self.assertEqual(c.multi, 1)

    def test_window_and_autosave(self):
        a = Sample()
        a.feed(bytes([4, 1] + [0]*12), 8)
        self.assertIsNone(a.started)
        for i in range(13):
            a.feed(packet(), 10 + i)
        self.assertEqual(len(a.active), 12)
        self.assertEqual(a.counts.reports, 12)
        with tempfile.TemporaryDirectory() as tmp:
            rows = []
            for i in range(2):
                rows.append(a.result(i, 'unknown', bool(i)))
                f = save(Path(tmp), rows) / 'summary.json'
                self.assertEqual(json.loads(f.read_text())['samples'], rows)
                self.assertEqual(f.stat().st_mode & 0o777, 0o600)
                self.assertNotIn('packet', f.read_text())

    def test_sensor_cadence(self):
        from power_noise import Cadence
        a = Cadence()
        report = bytearray(packet(64, 50))
        for i in range(15):
            report[6:8] = ((65530 + 70*i) % 65536).to_bytes(2, 'little')
            report[2] = i // 2
            a.feed(report, 3+i)
            a.window(3+i, 'window_motion')
        a.feed(packet(n=2), 17.9)
        a.feed(report, 18)
        data = a.result(0, 'lag', False)
        self.assertEqual(data['reports'], 16)
        self.assertEqual(data['multi'], 1)
        self.assertIsNone(a.last)
        for k, expected in dict(window_motion=15, repeated=7, moved=7, scan_gaps=0, noise=15).items():
            self.assertEqual(sum(b[k] for b in data['per_second']), expected)
