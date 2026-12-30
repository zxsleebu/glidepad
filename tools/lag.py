"""Local ELAN incident history. No input devices, coordinates, or raw log messages."""
import argparse
from contextlib import closing
from datetime import datetime
import json
import os
from pathlib import Path
import queue
import re
import signal
import sqlite3
import subprocess
import threading
import time

ROOT = Path.home() / '.local/state/glidepad-lag'
WEEK = 7 * 86400
JOURNAL = '/run/current-system/sw/bin/journalctl'
SYSTEMCTL = '/run/current-system/sw/bin/systemctl'


def connect(root):
    root.mkdir(mode=0o700, parents=True, exist_ok=True)
    db = sqlite3.connect(root/'history.sqlite3', timeout=3)
    db.execute('PRAGMA journal_mode=WAL')
    db.execute('PRAGMA synchronous=NORMAL')
    db.executescript("""
    CREATE TABLE IF NOT EXISTS samples(
        ts INTEGER PRIMARY KEY, ac INTEGER, irq_hz INTEGER, peak_hz INTEGER,
        late_ms INTEGER, niri_wait_ms INTEGER, niri_cpu_ms INTEGER,
        cpu_psi_ms INTEGER, io_psi_ms INTEGER, mem_psi_ms INTEGER);
    CREATE TABLE IF NOT EXISTS events(
        us INTEGER, kind TEXT, PRIMARY KEY(us,kind)) WITHOUT ROWID;
    """)
    return db


def prune(db, now):
    db.execute('DELETE FROM samples WHERE ts < ?', (now-WEEK,))
    db.execute('DELETE FROM events WHERE us < ?', ((now-WEEK)*1000000,))
    db.execute('DELETE FROM events WHERE us < (SELECT us FROM events ORDER BY us DESC LIMIT 1 OFFSET 19999)')


def read(path):
    try:
        return Path(path).read_text().strip()
    except OSError:
        return ''


def irq_path():
    for f in Path('/sys/kernel/irq').glob('*/actions'):
        if read(f) == 'ELAN1200:00':
            return f.parent/'per_cpu_count'


def irq_count(f):
    try:
        return sum(map(int, read(f).split(','))) if f else None
    except ValueError:
        return None


def niri_pid():
    try:
        pid = subprocess.check_output([SYSTEMCTL, '--user', 'show', 'niri.service',
                                       '-p', 'MainPID', '--value'], timeout=2, text=True).strip()
        if pid.isdigit() and read(f'/proc/{pid}/comm') == 'niri':
            return pid
    except (OSError, subprocess.SubprocessError):
        pass


def counters(pid):
    values = [None, None]
    if pid and read(f'/proc/{pid}/comm') == 'niri':
        parts = read(f'/proc/{pid}/schedstat').split()
        if len(parts) >= 2:
            values = [int(parts[1])/1e6, int(parts[0])/1e6]
    for name in ('cpu', 'io', 'memory'):
        m = re.search(r'^some .*total=(\d+)', read('/proc/pressure/'+name))
        values.append(int(m[1])/1000 if m else None)
    return values


def delta(a, b):
    return b-a if a is not None and b is not None and b >= a else None


def classify(msg):
    """Only fixed event names are persisted. Never store arbitrary journal text."""
    if 'ELAN1200' in msg or '04F3:309F' in msg:
        if 'Touch jump detected' in msg:
            return 'touch_jump'
        if 'rate limit exceeded' in msg:
            return 'jump_log_limited'
        if 'same frame' in msg:
            return 'contact_restart'
        if 'libinput error' in msg or 'i2c_hid' in msg:
            return 'elan_warning'
    if 'Glidepad ELAN' in msg:
        if 'power noise changed pointer delta' in msg:
            return 'elan_noise_filtered'
        if 'power noise matched' in msg:
            return 'elan_noise_matched'
        if 'clean report matched' in msg:
            return 'elan_clean_matched'
        if 'jump return suppressed' in msg:
            return 'elan_first_jump_return'
        if 'unavailable' in msg or 'open failed' in msg:
            return 'elan_fallback'
        if 'opened' in msg or 'matched' in msg:
            return 'elan_open'
    if 'libinput error' in msg and ('system is too slow' in msg or 'event processing lag' in msg):
        return 'input_delay'
    if 'pad-trace ' in msg and re.search(r'jumps=[1-9]', msg):
        return 'trace_jump'
    if 'i2c_designware' in msg and 'timeout' in msg.lower():
        return 'i2c_timeout'
    for pattern, tag in [('PM: suspend entry', 'suspend'), ('PM: suspend exit', 'resume'),
                         ('Lid opened', 'lid_open'), ('Lid closed', 'lid_close')]:
        if pattern in msg:
            return tag


def watch(out):
    args = [JOURNAL, '--follow', '--no-tail', '--since=-1h', '--no-pager',
            '-o', 'json', '--output-fields=MESSAGE', '-g',
            'ELAN1200|04F3:309F|Glidepad ELAN|libinput error|pad-trace |PM: suspend|Lid (opened|closed)|i2c_designware',
            '_SYSTEMD_USER_UNIT=niri.service', '+', '_TRANSPORT=kernel', '+',
            '_SYSTEMD_UNIT=systemd-logind.service']
    with subprocess.Popen(args, stdout=subprocess.PIPE) as child:
        for line in child.stdout:
            try:
                row = json.loads(line)
                msg = row.get('MESSAGE')
                kind = classify(msg) if isinstance(msg, str) else None
                if kind:
                    out.put_nowait((int(row['__REALTIME_TIMESTAMP']), kind))
            except (ValueError, KeyError, TypeError, queue.Full):
                continue


def sample_stats(intervals):
    seconds = sum(dt for dt, count in intervals)
    if any(count is None for dt, count in intervals) or seconds <= 0:
        return None, None
    return (round(sum(count for dt, count in intervals)/seconds),
            round(max(count/dt for dt, count in intervals if dt > 0)))


def record(db):
    stop = threading.Event()
    for sig in (signal.SIGTERM, signal.SIGINT):
        signal.signal(sig, lambda *_: stop.set())
    journal = queue.Queue(maxsize=512)
    events = []
    watcher = None
    last_ac = None
    tick = 0
    reset = True
    pid = path = None
    samples = []
    events.append((time.time_ns()//1000, 'logger_start'))
    while not stop.is_set():
        if tick % 60 == 0:
            if not watcher or not watcher.is_alive():
                if watcher:
                    events.append((time.time_ns()//1000, 'journal_restart'))
                watcher = threading.Thread(target=watch, args=(journal,), daemon=True)
                watcher.start()
            with db:
                prune(db, int(time.time()))
        # The user manager can start before niri is running at login.
        if reset or tick % 60 == 0 or (not pid or not path) and tick % 5 == 0:
            path, pid = irq_path(), niri_pid()
            reset = False
            prev = counters(pid)
            num = irq_count(path)
            start = time.clock_gettime(time.CLOCK_BOOTTIME)
        intervals = []
        for _ in range(4):
            if stop.wait(.25):
                break
            now = time.clock_gettime(time.CLOCK_BOOTTIME)
            new = irq_count(path)
            intervals.append((now-start, delta(num, new)))
            num, start = new, now
        if stop.is_set():
            break
        cur = counters(pid)
        diffs = [round(d) if (d := delta(a,b)) is not None else None for a,b in zip(prev,cur)]
        prev = cur
        ts = time.time_ns()//1000
        online = read('/sys/class/power_supply/AC0/online')
        ac = int(online) if online in ('0','1') else None
        if ac != last_ac and ac is not None:
            events.append((ts, 'ac' if ac else 'battery'))
        last_ac = ac
        rate, peak = sample_stats(intervals)
        late = max(0, round(1000*max(dt for dt, _ in intervals))-250)
        if late > 2000:
            events.append((ts, 'sampling_gap'))
            reset = True
        else:
            samples.append((ts//1000000, ac, rate, peak, late, *diffs))
        tick += 1
        if tick % 5 == 0 or events or not journal.empty():
            flush(db, samples, events, journal)
    flush(db, samples, events, journal)


def flush(db, samples, events, journal):
    events.extend(journal.get_nowait() for _ in range(journal.qsize()))
    with db:
        db.executemany('INSERT OR REPLACE INTO samples VALUES (?,?,?,?,?,?,?,?,?,?)', samples)
        db.executemany('INSERT OR IGNORE INTO events VALUES (?,?)', events)
    samples.clear()
    events.clear()


def show(db, minutes, at):
    end = int(at.timestamp()) if at else int(time.time())
    start = end - minutes*60
    def stamp(t):
        return datetime.fromtimestamp(t).isoformat(' ', timespec='seconds')
    print(stamp(start), '—', stamp(end), '(local)')
    for us, kind in db.execute('SELECT us,kind FROM events WHERE us BETWEEN ? AND ? ORDER BY us',
                               (start*1000000, end*1000000+999999)):
        print(stamp(us/1e6), kind)
    print('minute              AC  seconds  max_IRQ/s  peak_IRQ/s  late  niri_wait  niri_run  CPU  IO  MEM  (max ms per sample)')
    for t, ac, *fields in db.execute('''SELECT ts/60*60, ac, count(*), max(irq_hz), max(peak_hz),
        max(late_ms), max(niri_wait_ms), max(niri_cpu_ms), max(cpu_psi_ms), max(io_psi_ms),
        max(mem_psi_ms) FROM samples WHERE ts BETWEEN ? AND ? GROUP BY 1,2 ORDER BY min(ts)''', (start, end)):
        print(stamp(t), ac, *('—' if x is None else x for x in fields), sep='  ')


def main():
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['record', 'mark', 'smooth', 'show'], nargs='?', default='show')
    parser.add_argument('--minutes', type=int, default=10)
    parser.add_argument('--at', type=datetime.fromisoformat,
                        help='local end of range or marker time, YYYY-MM-DDTHH:MM:SS')
    args = parser.parse_args()
    with closing(connect(ROOT)) as db:
        if args.action == 'record':
            record(db)
        elif args.action in ('mark', 'smooth'):
            stamp = args.at or datetime.now()
            kind = 'user_lag' if args.action == 'mark' else 'user_smooth'
            with db:
                db.execute('INSERT OR IGNORE INTO events VALUES (?,?)', (round(stamp.timestamp()*1e6), kind))
            print('Отмечено', stamp.isoformat(timespec='seconds'), kind)
        else:
            show(db, args.minutes, args.at)


if __name__ == '__main__':
    main()
