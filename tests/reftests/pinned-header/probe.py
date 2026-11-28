#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# probe.py -- the measurement behind docs/design/pinned-header.md, "Where the position comes from".
# A GtkScrollable wrapper between a GtkScrolledWindow and a sectioned GtkListView resolves the
# pinned header in its own size_allocate, from public API only, and counts the frames in which the
# painted header was not the one the finished layout asks for.
#
#   ./dev/headless-run --size 800x600 -- python3 tests/reftests/pinned-header/probe.py [out.png]
import sys
import gi
gi.require_version('Gtk', '4.0')
gi.require_version('Adw', '1')
from gi.repository import Adw, Gio, GLib, GObject, Graphene, Gsk, Gtk

Adw.init()
SIZES = [2, 12, 1, 3, 400, 6, 9, 1, 30]


class Pin(Gtk.Widget, Gtk.Scrollable):
    hadjustment = GObject.Property(type=Gtk.Adjustment)
    vadjustment = GObject.Property(type=Gtk.Adjustment)
    hscroll_policy = GObject.Property(type=Gtk.ScrollablePolicy, default=Gtk.ScrollablePolicy.MINIMUM)
    vscroll_policy = GObject.Property(type=Gtk.ScrollablePolicy, default=Gtk.ScrollablePolicy.MINIMUM)

    def __init__(self, model, row_factory, classes):
        super().__init__()
        self.live = {}
        hf = Gtk.SignalListItemFactory()
        hf.connect('setup', lambda f, o: o.set_child(Gtk.Label(xalign=0)))
        hf.connect('bind', self.bind)
        hf.connect('unbind', lambda f, o: self.live.pop(o.get_child(), None))
        self.lv = Gtk.ListView(model=model, factory=row_factory, header_factory=hf, css_classes=classes)
        self.lv.set_parent(self)
        for p in ('hadjustment', 'vadjustment', 'hscroll-policy', 'vscroll-policy'):
            self.bind_property(p, self.lv, p, GObject.BindingFlags.BIDIRECTIONAL)
        self.label = Gtk.Label(xalign=0, hexpand=True)
        head = Gtk.Box(css_name='header')
        head.append(self.label)
        self.holder = Gtk.Box(css_name='listview', css_classes=['view'] + classes)
        self.holder.append(head)
        self.holder.set_parent(self)
        self.holder.set_can_focus(False)
        self.res = self.painted = None
        self.strip = 0
        self.allocs = 0
        self.connect('notify::vadjustment', self.adj)

    def bind(self, f, o):
        o.get_child().set_label('Section %d' % o.get_start())
        self.live[o.get_child()] = o

    def adj(self, *a):
        if self.vadjustment:
            self.vadjustment.connect('value-changed', lambda a: self.queue_allocate())

    def resolve(self, height):
        c = self.lv.get_first_child()
        while c:
            if c.get_child_visible():
                ok, b = c.compute_bounds(self)
                if ok and b.origin.y + b.size.height > 0:
                    break
            c = c.get_next_sibling()
        while c and c.get_first_child() not in self.live:
            c = c.get_prev_sibling()
        if not c:
            return None
        if c.get_child_visible() and c.compute_bounds(self)[1].origin.y >= 0:
            return (self.live[c.get_first_child()].get_start(), None)
        n = c.get_next_sibling()
        while n and n.get_first_child() not in self.live:
            n = n.get_next_sibling()
        y = 0
        if n and n.get_child_visible():
            y = min(0, round(n.compute_bounds(self)[1].origin.y) - height)
        return (self.live[c.get_first_child()].get_start(), y)

    def do_measure(self, o, f):
        return self.lv.measure(o, f)

    def do_size_allocate(self, w, h, b):
        self.allocs += 1
        self.lv.allocate(w, h, b, None)
        hh = self.holder.measure(Gtk.Orientation.VERTICAL, w)[1]
        self.res = self.resolve(hh)
        pinned = self.res is not None and self.res[1] is not None
        self.holder.set_child_visible(pinned)
        self.strip = 0
        if pinned:
            self.label.set_label('Section %d' % self.res[0])
            self.holder.allocate(w, hh, -1, Gsk.Transform().translate(Graphene.Point().init(0, self.res[1])))
            self.strip = hh + self.res[1]

    def do_get_border(self):
        b = Gtk.Border()
        b.top = self.strip
        return True, b

    def do_snapshot(self, snap):
        w, h = self.get_width(), self.get_height()
        snap.push_clip(Graphene.Rect().init(0, self.strip, w, h - self.strip))
        self.snapshot_child(self.lv, snap)
        snap.pop()
        if self.strip > 0:
            self.snapshot_child(self.holder, snap)
        self.painted = (self.res, self.label.get_label())


store = Gio.ListStore(item_type=Gtk.StringList)
for i, n in enumerate(SIZES):
    store.append(Gtk.StringList.new([f'S{i} row {j}' for j in range(n)]))
model = Gtk.NoSelection(model=Gtk.FlattenListModel(model=store))
rf = Gtk.SignalListItemFactory()
rf.connect('setup', lambda f, o: o.set_child(Gtk.Label(xalign=0)))
rf.connect('bind', lambda f, o: o.get_child().set_label(o.get_item().get_string()))
pin = Pin(model, rf, ['rich-list'])
sw = Gtk.ScrolledWindow(child=pin, hscrollbar_policy=Gtk.PolicyType.NEVER, css_classes=['undershoot-top'])
win = Gtk.Window(child=sw, default_width=360, default_height=294, decorated=False)
win.present()
loop = GLib.MainLoop()
adj = sw.get_vadjustment()
stat = dict(frames=0, late=0, wrong_label=0)
seq = [937] * 12 + [-413] * 20 + [7] * 40 + [-3000, 5000, -9000, 20000, -20000, 160]
state = dict(i=0, armed=False)


def truth():
    hh = pin.holder.measure(Gtk.Orientation.VERTICAL, pin.get_width())[1]
    return pin.resolve(hh)


def tick(widget, clock):
    if state['i'] >= len(seq):
        GLib.timeout_add(300, finish)
        return False
    adj.set_value(adj.get_value() + seq[state['i']])
    state['i'] += 1
    state['armed'] = True
    return True


def after_paint(clock):
    if not state['armed']:
        return
    t = truth()
    stat['frames'] += 1
    if pin.painted is None or pin.painted[0] != t:
        stat['late'] += 1
    elif t and t[1] is not None and pin.painted[1] != 'Section %d' % t[0]:
        stat['wrong_label'] += 1


def finish():
    picked = win.pick(180, 10, Gtk.PickFlags.DEFAULT)
    chain = []
    p = picked
    while p:
        chain.append(type(p).__name__)
        p = p.get_parent()
    print(stat, 'allocs', pin.allocs, 'value', adj.get_value(), 'resolved', pin.res, 'strip', pin.strip)
    print('pick(180,10):', ' < '.join(chain))
    print('child of scrolled window:', type(sw.get_child()).__name__, 'holder h', pin.holder.get_height())
    if len(sys.argv) > 1:
        snap = Gtk.Snapshot()
        Gtk.WidgetPaintable.new(win).snapshot(snap, 360, 294)
        node = snap.to_node()
        win.get_renderer().render_texture(node, Graphene.Rect().init(0, 0, 360, 294)).save_to_png(sys.argv[1])
    loop.quit()
    return False


def start():
    win.get_frame_clock().connect('after-paint', after_paint)
    pin.add_tick_callback(tick)
    return False


GLib.timeout_add(500, start)
loop.run()
