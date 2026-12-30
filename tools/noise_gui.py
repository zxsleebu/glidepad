"""Self-paced comparison of two battery stations, with no raw report export."""
from pathlib import Path
import os
import time

from gi.repository import Gdk, GLib, Gtk
from power_noise import Cadence, Sample, save

AC = Path('/sys/class/power_supply/AC0/online')
CSS = b"""
.noise-title { font-size: 26px; font-weight: bold; }
.noise-clock { font-size: 40px; font-weight: bold; color: #83e7ca; font-feature-settings: "tnum"; }
progressbar trough { min-height: 9px; background: #253649; }
progressbar progress { min-height: 9px; background: #56e3bf; }
"""


class NoiseWindow(Gtk.ApplicationWindow):
    def __init__(self, app, fd, pad, style, cadence=False):
        super().__init__(application=app, title='Glidepad · Питание ELAN',
                         default_width=750, default_height=490)
        self.fd, self.pad = fd, pad
        self.cadence = cadence
        self.rows = []
        self.folder = None
        self.switched = False
        self.stage = 'ready'
        self.online = None
        self.check_at = 0
        css = Gtk.CssProvider()
        css.load_from_bytes(GLib.Bytes.new(style + CSS))
        Gtk.StyleContext.add_provider_for_display(self.get_display(), css, 800)
        root = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=14)
        for side in ('start', 'end', 'top', 'bottom'):
            getattr(root, 'set_margin_' + side)(22)
        self.set_child(root)

        def text(style):
            w = Gtk.Label(xalign=0, wrap=True, max_width_chars=62)
            w.add_css_class(style)
            root.append(w)
            return w

        self.badge = text('notice')
        self.title_line = text('noise-title')
        self.prompt = text('instruction')
        self.clock = text('noise-clock')
        self.clock.set_vexpand(True)
        self.bar = Gtk.ProgressBar()
        root.append(self.bar)
        self.status = text('notice')
        self.actions = Gtk.Box(spacing=10)
        root.append(self.actions)
        for name, feel in [('1   Плавно', 'smooth'), ('2   Рывки', 'lag'), ('3   Не уверен', 'unknown')]:
            btn = Gtk.Button(label=name, hexpand=True)
            btn.connect('clicked', lambda _, f=feel: self.start(f))
            self.actions.append(btn)
        self.stop = Gtk.Button(label='Остановить пробу    ·    Esc')
        self.stop.connect('clicked', lambda _: self.cancel())
        root.append(self.stop)
        self.info = text('muted')
        self.info.set_text('Сохраняются только счётчики и метки проб. Курсор остановится на время замера.')
        if cadence:
            self.info.set_text('Курсор свободен. Считаем отчёты ELAN и движения внутри окна. Координаты не сохраняются.')
            pointer = Gtk.EventControllerMotion()
            pointer.set_propagation_phase(Gtk.PropagationPhase.CAPTURE)
            pointer.connect('motion', lambda *_: self.motion('window_motion'))
            pointer.connect('leave', lambda *_: self.motion('window_exits'))
            self.add_controller(pointer)
        keys = Gtk.EventControllerKey()
        keys.connect('key-pressed', self.key)
        self.add_controller(keys)
        self.connect('close-request', self.close_test)
        self.connect('notify::is-active', self.focus_changed)
        self.prepare()
        self.timer = GLib.timeout_add(16, self.tick)

    def motion(self, event):
        if self.stage == 'live':
            self.sample.window(time.monotonic(), event)

    def prepare(self, note=''):
        self.stage = 'ready'
        self.sample = None
        self.actions.set_visible(True)
        self.stop.set_visible(False)
        self.title_line.set_text('Станция, где обычно лагает' if self.rows else 'Станция, где обычно плавно')
        self.prompt.set_text(('Переключи тот же блок питания на проблемную станцию. ' if self.rows else
                              'Подключи станцию, с которой курсор двигался плавно. ') +
                             'Проведи одним пальцем по центру несколько раз. Убери руку и выбери, как двигался курсор.')
        self.clock.set_text('Проба 2 / 2' if self.rows else 'Проба 1 / 2')
        if self.cadence:
            self.title_line.set_text('Как часто ELAN обновляет координаты')
            self.prompt.set_text('Проверь курсор, убери палец и выбери ощущение. Затем 15 секунд води пальцем влево-вправо, не отрывая его. Держи курсор внутри окна.')
            self.clock.set_text('Одна проба')
        self.bar.set_fraction(0)
        self.note = note
        self.power()

    def power(self):
        self.online = self.fd is None or AC.read_text().strip() == '1'
        if self.rows and not self.online:
            self.switched = True
        self.badge.set_text('ДЕМО   /   Данные вымышлены' if self.fd is None else
                            'ELAN1200   /   Питание подключено' if self.online else
                            'ELAN1200   /   Ноутбук на батарее')
        if self.stage == 'ready':
            self.actions.set_sensitive(self.online)
            self.status.set_text('Подключи питание для старта.' if not self.online else
                                 self.note or 'Нажми 1, 2 или 3 на клавиатуре, чтобы начать пробу.')

    def key(self, _, key, *args):
        if key == Gdk.KEY_Escape:
            self.cancel()
            return True
        choices = {Gdk.KEY_1: 'smooth', Gdk.KEY_2: 'lag', Gdk.KEY_3: 'unknown'}
        if key in choices:
            self.start(choices[key])
            return True
        return False

    def start(self, feel):
        if self.stage != 'ready' or not self.online:
            return
        self.feel = feel
        self.sample = Cadence() if self.cadence else Sample()
        self.stage = 'arming'
        self.since = time.monotonic()
        self.title_line.set_text('Убери руку с тачпада')
        self.prompt.set_text('Затем води одним пальцем влево и вправо через центр. Касайся легко, без клика.')
        self.clock.set_text('Приготовься')
        self.actions.set_visible(False)
        self.stop.set_visible(True)
        self.status.set_text('Подожди сигнала старта.')

    def release(self):
        if self.pad:
            self.pad.release()
        self.set_cursor_from_name('default')

    def focus_changed(self, *_):
        if not self.is_active() and self.stage in ('arming', 'live', 'lift'):
            self.cancel()

    def cancel(self):
        if self.stage in ('done', 'error'):
            self.close()
        elif self.stage == 'lift':
            self.finish()
        elif self.stage != 'ready':
            self.release()
            self.prepare('Проба прервана. Можно повторить.')

    def close_test(self, *_):
        self.release()
        self.sample = None
        if self.timer:
            GLib.source_remove(self.timer)
            self.timer = None
        return False

    def packets(self):
        for _ in range(256):
            try:
                data = os.read(self.fd, 4096)
            except BlockingIOError:
                return
            if not data:
                raise OSError('ELAN отключён')
            yield data

    def tick(self):
        try:
            self.step(time.monotonic())
        except Exception as exc:
            self.release()
            self.sample = None
            self.stage = 'error'
            self.title_line.set_text('Проба остановлена')
            self.prompt.set_text(str(exc))
            self.clock.set_text('')
            self.status.set_text('Курсор свободен.')
            self.actions.set_visible(False)
            self.stop.set_visible(True)
            self.stop.set_label('Закрыть')
        if self.stage in ('done', 'error'):
            self.timer = None
            return False
        return True

    def step(self, now):
        if now >= self.check_at:
            self.check_at = now + .2
            self.power()
        if self.stage == 'ready':
            return
        if self.stage == 'lift':
            if now - self.since > 5 or not self.pad.busy():
                self.finish()
            return
        if not self.online or not self.is_active() or now - self.since > 45:
            self.cancel()
            return
        if self.stage == 'arming':
            if now - self.since < 1:
                return
            if self.pad and (self.pad.busy() if self.cadence else not self.pad.acquire()):
                return
            if self.fd is not None:
                for _ in self.packets():
                    pass  # Flush stale reports, including the station switch.
            self.stage = 'live'
            if not self.cadence:
                self.set_cursor_from_name('none')
            self.title_line.set_text('Води одним пальцем по центру')
            self.clock.set_text('Жду касания')
            self.status.set_text('Курсор оставь внутри окна. Не печатай до конца пробы.' if self.cadence
                                 else 'Отсчёт начнётся при касании. Курсор временно остановлен.')
            return

        if self.fd is None:
            packet = bytes([4, 3] + [0]*6 + [1, 0x40 if self.rows else 0, 25, 34, 0, 0])
            self.sample.feed(packet, now)
        else:
            for packet in self.packets():
                self.sample.feed(packet, now)
        if self.sample.started is None:
            return
        elapsed = now - self.sample.started
        if elapsed < self.sample.seconds:
            self.clock.set_text(f'{self.sample.seconds-elapsed:.1f} с')
            self.bar.set_fraction(elapsed / self.sample.seconds)
            self.status.set_text(f'Продолжай до конца полосы    ·    Отчётов {self.sample.counts.reports}')
            return
        self.power()
        if not self.online or (not self.cadence and len(self.sample.active) < 8):
            self.release()
            self.prepare('Повтори с подключённым питанием. Веди палец до конца пробы.')
            return
        result = self.sample.result(len(self.rows), self.feel, self.switched)
        if self.fd is not None:
            self.folder = save(self.folder, self.rows + [result])
        self.rows.append(result)
        # A release without a matching down confuses libevdev in the compositor.
        # Save first, then keep the grab just until the user lifts off.
        if self.pad and not self.cadence and self.pad.busy():
            self.stage = 'lift'
            self.since = now
            self.title_line.set_text('Убери палец с тачпада')
            self.clock.set_text('Готово')
            self.bar.set_fraction(1)
            self.prompt.set_text('Проба записана. Отпусти палец, чтобы вернуть курсор.')
            self.status.set_text('Замер закончен.')
            self.stop.set_label('Вернуть курсор    ·    Esc')
            return
        self.finish()

    def finish(self):
        self.release()
        self.stop.set_label('Остановить пробу    ·    Esc')
        if self.cadence:
            self.stage = 'done'
            self.bar.set_fraction(1)
            self.title_line.set_text('Проба завершена')
            row = self.rows[0]
            changes = sum(b['moved'] for b in row['per_second'])
            seconds = row['seconds']
            self.prompt.set_text('Считаем изменения позиции пальца до фильтра. Результат зависит от скорости движения.')
            self.clock.set_text(f"{row['reports']/seconds:.0f} отчётов/с  ·  {changes/seconds:.0f} изменений/с")
            self.status.set_text(f"Контакт в {row['active_seconds']} из {seconds} секунд. "
                                 + ('Для сравнения повтори без отрыва пальца.'
                                    if row['active_seconds'] < seconds or row['multi'] else ''))
            self.info.set_text(f'Сохранено в {self.folder.name}/summary.json в домашней папке.' if self.folder
                               else 'Демо. Файлы не создавались.')
            self.stop.set_label('Закрыть')
            return
        if len(self.rows) == 1:
            self.prepare('Первая проба готова. После смены станции проверь курсор и выбери ответ.')
            return
        self.stage = 'done'
        self.title_line.set_text('Обе пробы готовы')
        self.prompt.set_text('Проверяемый бит встретился в следующих отчётах')
        self.bar.set_fraction(1)
        self.clock.set_text('\n'.join(f'{i}   ·   {r["bit6"]} из {r["reports"]}'
                                       for i, r in enumerate(self.rows, 1)))
        self.status.set_text('Курсор свободен. Значение бита на этой модели пока не подтверждено.')
        self.stop.set_label('Закрыть')
        self.info.set_text(f'Сохранено в {self.folder.name}/summary.json в домашней папке.' if self.folder
                           else 'Демо. Файлы не создавались.')
