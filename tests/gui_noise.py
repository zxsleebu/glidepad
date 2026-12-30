"""Synthetic GTK smoke test with a pipe instead of an ELAN device."""
import json
import os
from pathlib import Path
import sys
import tempfile
import time
from unittest.mock import Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from calibrate_gui import GLib, Gtk, STYLE
import noise_gui

app = Gtk.Application()
app.register()
fd, out = os.pipe2(os.O_NONBLOCK)
with tempfile.TemporaryDirectory() as tmp, patch('power_noise.Path.home', return_value=Path(tmp)):
    ac = Path(tmp)/'online'
    noise_gui.AC = ac
    ac.write_text('1')
    pad = Mock()
    w = noise_gui.NoiseWindow(app, fd, pad, STYLE)
    GLib.source_remove(w.timer)
    w.timer = None
    w.is_active = lambda: True
    w.present()
    for _ in range(30):
        GLib.MainContext.default().iteration(False)
    now = time.monotonic()
    w.start('unknown')
    w.step(now+2)
    assert w.stage == 'live'
    ac.write_text('0')
    w.step(now+3)
    assert w.stage == 'ready' and not w.rows and not w.online
    pad.release.assert_called()
    for index, feel in enumerate(['smooth', 'lag']):
        ac.write_text('1')
        now = time.monotonic()
        w.power()
        w.start(feel)
        pkt = bytes([4, 3]+[0]*6+[1, index*64, 50, 0, 0, 0])
        os.write(out, pkt)
        w.step(now+2)
        assert w.stage == 'live' and w.sample.started is None
        pad.busy.return_value = True
        for i in range(13):
            os.write(out, pkt)
            w.step(now+3+i)
        saved = json.loads((w.folder/'summary.json').read_text())['samples']
        assert w.stage == 'lift'
        pad.busy.return_value = False
        w.step(now+15.1)
        assert len(saved) == index+1 and saved[index]['bit6'] == 12*index
        assert saved[index]['feel'] == feel
        assert w.measure(Gtk.Orientation.VERTICAL, 740).minimum < 600
        if not index:
            ac.write_text('0')
            w.power()
    assert saved[1]['observed_unplug'] and w.stage == 'done'
    w.close()

    pad = Mock()
    pad.busy.return_value = False
    w = noise_gui.NoiseWindow(app, fd, pad, STYLE, cadence=True)
    GLib.source_remove(w.timer)
    w.timer = None
    w.is_active = lambda: True
    w.present()
    w.start('lag')
    now = time.monotonic()
    w.step(now+1.2)
    assert w.stage == 'live' and w.sample.started is None
    for i in range(16):
        os.write(out, pkt)
        w.step(now+2+i)
    assert w.stage == 'done' and '0 изменений/с' in w.clock.get_text()
    pad.acquire.assert_not_called()
    sample = json.loads((w.folder/'summary.json').read_text())['samples'][0]
    assert sample['mode'] == 'cadence' and len(sample['per_second']) == 15
    assert sample['reports'] == 15 and sample['active_seconds'] == 15
    w.close()
os.close(out)
os.close(fd)
print('GTK noise wizard OK')
