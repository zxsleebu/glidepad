"""Software-only checks for the ELAN counter logger."""
from contextlib import redirect_stdout
from datetime import datetime
import io
from pathlib import Path
import queue
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import lag


class LagHistory(unittest.TestCase):
    def test_elapsed_time_and_resets(self):
        self.assertEqual(lag.sample_stats([(.25, 100), (.75, 150)]), (250, 400))
        self.assertEqual(lag.delta(10, 10), 0)
        for bad in [lag.delta(90, 2), lag.delta(None, 1), lag.delta(1, None)]:
            self.assertEqual(lag.sample_stats([(.25, 40), (.25, bad)]), (None, None))

    def test_journal_allowlist(self):
        self.assertEqual(lag.classify('ELAN1200:00 Touch jump detected details'), 'touch_jump')
        self.assertEqual(lag.classify('ELAN1200:00 rate limit exceeded'), 'jump_log_limited')
        self.assertEqual(lag.classify('Glidepad ELAN jump return suppressed'), 'elan_first_jump_return')
        self.assertEqual(lag.classify('Glidepad ELAN clean report matched'), 'elan_clean_matched')
        self.assertEqual(lag.classify('Glidepad ELAN power noise matched'), 'elan_noise_matched')
        self.assertEqual(lag.classify('Glidepad ELAN power noise changed pointer delta'), 'elan_noise_filtered')
        self.assertIsNone(lag.classify('Touch jump detected other device'))
        self.assertIsNone(lag.classify('niri: unrelated log message'))

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name) / 'state'
        self.db = lag.connect(self.root)
        self.addCleanup(self.db.close)

    def test_history_retention_and_replay(self):
        journal = queue.Queue()
        journal.put((1000000, 'touch_jump'))
        journal.put((1000000, 'touch_jump'))
        events = [(2000000, 'battery')]
        samples = [(ts, 0, 146, 148, 1, 2, 3, 4, 5, 6) for ts in (1, 2)]
        lag.flush(self.db, samples, events, journal)
        self.assertEqual(samples, [])
        self.assertEqual(events, [])
        self.assertTrue(journal.empty())
        self.assertEqual(self.db.execute('SELECT count(*) FROM events').fetchone(), (2,))
        lag.prune(self.db, lag.WEEK + 2)
        self.assertEqual(list(self.db.execute('SELECT ts FROM samples')), [(2,)])
        self.assertEqual(list(self.db.execute('SELECT kind FROM events')), [('battery',)])

    def test_time_window_and_power(self):
        journal = queue.Queue()
        samples = [(ts, ac, rate, rate, 1, None, None, 0, 0, 0)
                   for ts, ac, rate in [(120, 0, 145), (121, 1, 321), (122, 0, 444)]]
        lag.flush(self.db, samples, [], journal)
        with redirect_stdout(io.StringIO()) as out:
            lag.show(self.db, 1, datetime.fromtimestamp(121))
        self.assertIn('  0  1  145', out.getvalue())
        self.assertIn('  1  1  321', out.getvalue())
        self.assertNotIn('444', out.getvalue())

    def test_markers(self):
        for action in ('mark', 'smooth'):
            args = ['lag.py', action, '--at', '2000-01-01T12:00:00']
            with patch.object(lag, 'ROOT', self.root), patch.object(sys, 'argv', args), redirect_stdout(io.StringIO()):
                lag.main()
        self.assertEqual(list(self.db.execute('SELECT kind FROM events ORDER BY kind')),
                         [('user_lag',), ('user_smooth',)])
