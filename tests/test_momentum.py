"""Numerical fixtures from MultitouchHID 23G93. See docs/momentum.md."""

import hashlib
from pathlib import Path
import struct
import sys
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from momentum import Estimator, FRAME, replay


class ScrollMomentum(unittest.TestCase):
    def test_filter_and_direction_change(self):
        state = Estimator()
        samples = [(0, 0), (2, -4), (6, -14), (9, -19), (8, -18), (8, -17)]
        for i, delta in enumerate(samples, 1):
            self.assertEqual(state.update(*delta, .008, .008 * i), i == 1)
        self.assertEqual(state.velocity, (7.932576656341553, -17.488985061645508))
        self.assertEqual(state.direction, (2.8176205158233643, -6.142041206359863))
        self.assertEqual(state.speed, 11.526406288146973)
        self.assertEqual(state.launch(), (-7, 17))
        self.assertFalse(state.update(0, 0, .008, .056))
        self.assertEqual(state.velocity, (6.742690563201904, -14.86563777923584))
        self.assertFalse(state.update(-1, -18, .008, .064))
        self.assertEqual(state.velocity, (0., -16.940584182739258))
        self.assertTrue(state.update(-1, 15, .008, .072))
        self.assertEqual(state.velocity, (-0.1499999761581421, 0.))

    def test_reset(self):
        state = Estimator()
        state.update(16, -1, .001, .7, .01)
        self.assertEqual(state.velocity, (0.4401206970214844, -0.027507543563842773))
        state.update(0, 0, .008, .7, .1)
        self.assertNotEqual(state, Estimator())
        state.update(0, 0, .008, .7, .101)
        self.assertEqual(state, Estimator())

    def test_launch(self):
        self.assertEqual(Estimator((6., -2.)).launch(), (-6, 2))
        self.assertEqual(Estimator((-2., 7.)).launch(), (0, -7))
        self.assertIsNone(Estimator((4.9, 2.8)).launch())
        self.assertIsNone(Estimator((3., 4.)).launch(.05))
        self.assertEqual(Estimator((3., 4.)).launch(.051), (-3, -4))

    def test_rate_switch_and_fallback(self):
        ticks = list(replay((23, -11), .008, 80))
        self.assertEqual(ticks[0][1:], (34, -17))
        self.assertLess(ticks[0][0], FRAME)
        self.assertEqual(ticks[-1], (FRAME, 1, 0))
        self.assertEqual(list(replay((4, 4), .02, 120)), list(replay((4, 4), .02)))
        for dt in (0., .0009, .101):
            self.assertEqual(list(replay((8, 0), dt)), list(replay((8, 0), .01)))

    def test_callback_vectors(self):
        # Each digest covers every binary32 interval and signed integer pair.
        fixtures = [
            (10, 2, .008, 60, 39, 302, 60,
             "67f59603ccb5825db1cd112ab524f14a1fd5267d0d1e9d7697a4a417e13318ec"),
            (23, -11, .008, 80, 75, 807, -389,
             "7c1d433691fb6103c0ec30e6d7ff82d8aef59ed8c63d7d156036af2f2e87867a"),
            (6, -3, .012, 120, 41, 103, -54,
             "2a54658721f122016e00533eac2b12cea067415873a83852a7a1e31d317e198c"),
            (40, -16, .008, 500, 445, 1427, -558,
             "958afaa277fef02ff51c31cb7f8495fb4133524be9085bc7d229955e0e7ee857"),
        ]
        for x, y, dt, hz, n, sx, sy, digest in fixtures:
            with self.subTest(seed=(x, y), rate=hz):
                ticks = list(replay((x, y), dt, hz))
                self.assertEqual(len(ticks), n)
                self.assertEqual(sum(d[1] for d in ticks), sx)
                self.assertEqual(sum(d[2] for d in ticks), sy)
                data = b"".join(struct.pack("<fii", *tick) for tick in ticks)
                self.assertEqual(hashlib.sha256(data).hexdigest(), digest)


if __name__ == "__main__":
    unittest.main()
