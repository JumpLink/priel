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
import os
import sys
import gi
gi.require_version('Gtk', '4.0')
gi.require_version('Adw', '1')
from gi.repository import Adw, Gdk, Gio, GLib, GObject, Graphene, Gsk, Gtk

Adw.init()
css = Gtk.CssProvider()
css.load_from_string('listview.pinned { padding: 0; margin: 0; border: none; border-radius: 0; box-shadow: none; }')
Gtk.StyleContext.add_provider_for_display(Gdk.Display.get_default(), css, Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION)
SIZES = [2, 12, 1, 3, 400, 6, 9, 1, 30]
CLASSES = sys.argv[2].split(',') if len(sys.argv) > 2 else ['rich-list']
FOCUS_RULE = not os.environ.get('P55_NO_FOCUS_RULE')
REBIND = not os.environ.get('P55_NO_REBIND')
STARTS = [sum(SIZES[:i]) for i in range(len(SIZES))]


class Pin(Gtk.Widget, Gtk.Scrollable):
    hadjustment = GObject.Property(type=Gtk.Adjustment)
    vadjustment = GObject.Property(type=Gtk.Adjustment)
    hscroll_policy = GObject.Property(type=Gtk.ScrollablePolicy, default=Gtk.ScrollablePolicy.MINIMUM)
    vscroll_policy = GObject.Property(type=Gtk.ScrollablePolicy, default=Gtk.ScrollablePolicy.MINIMUM)

    def __init__(self, lv):
        super().__init__()
        self.live = {}
        self.lv = lv
        hf = lv.get_header_factory()
        hf.connect_after('bind', lambda f, o: self.live.__setitem__(o.get_child(), o))
        hf.connect('unbind', lambda f, o: self.live.pop(o.get_child(), None))
        if REBIND:
            # headers bound before the wrapper listened are bound again
            lv.set_header_factory(None)
            lv.set_header_factory(hf)
        lv.set_parent(self)
        for p in ('hadjustment', 'vadjustment', 'hscroll-policy', 'vscroll-policy'):
            self.bind_property(p, lv, p, GObject.BindingFlags.BIDIRECTIONAL)
        # the pinned copy: a stock list view over a slice of the same model, with the same factory
        self.slice = Gtk.SliceListModel(model=lv.get_model(), offset=0, size=0)
        self.holder = Gtk.ListView(model=Gtk.NoSelection(model=self.slice), header_factory=hf,
                                   css_classes=lv.get_css_classes() + ['pinned'], can_focus=False)
        self.holder.set_parent(self)
        self.res = self.painted = None
        self.shown = None
        self.strip = self.height = 0
        self.allocs = 0
        self.kids = self.bad = self.changes = self.tmax = self.fixes = self.moved = self.tcopy = 0
        self.focus_moved = False
        self.connect('notify::vadjustment', self.adj)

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
        h = self.live[c.get_first_child()]
        if c.get_child_visible() and c.compute_bounds(self)[1].origin.y >= 0:
            return (h.get_start(), h.get_end(), None)
        n = c.get_next_sibling()
        while n and n.get_first_child() not in self.live:
            n = n.get_next_sibling()
        y = 0
        if n and n.get_child_visible():
            y = min(0, round(n.compute_bounds(self)[1].origin.y) - height)
        return (h.get_start(), h.get_end(), y)

    def copy_label(self):
        hw = self.holder.get_first_child()
        return hw.get_first_child().get_label() if hw and hw.get_first_child() else None

    def do_measure(self, o, f):
        return self.lv.measure(o, f)

    def do_size_allocate(self, w, h, b):
        self.allocs += 1
        t0 = GLib.get_monotonic_time()
        self.lv.allocate(w, h, b, None)
        self.place(w)
        if self.focus_moved:
            # the list scrolls a newly focused row to its own upper edge, which is under the copy
            self.focus_moved = False
            row = self.focus_row()
            if FOCUS_RULE and row is not None and row.get_child_visible():
                top = round(row.compute_bounds(self)[1].origin.y)
                if top < self.strip:
                    self.vadjustment.set_value(self.vadjustment.get_value() - (self.height - top))
                    self.lv.allocate(w, h, b, None)
                    self.place(w)
                    self.moved += 1
        self.tmax = max(self.tmax, GLib.get_monotonic_time() - t0)

    def focus_row(self):
        row = self.get_root().get_focus()
        while row is not None and row.get_parent() is not self.lv:
            row = row.get_parent()
        return row

    def place(self, w):
        t0 = GLib.get_monotonic_time()
        self.place_copy(w)
        self.tcopy = max(self.tcopy, GLib.get_monotonic_time() - t0)

    def place_copy(self, w):
        self.res = self.resolve(self.height)
        pinned = self.res is not None and self.res[2] is not None
        if pinned and self.shown != self.res[:2]:
            self.shown = self.res[:2]
            self.slice.set_offset(self.res[0])
            self.slice.set_size(self.res[1] - self.res[0])
            # the copy anchors on a row, which would scroll its header out: hold it at its start
            self.holder.get_vadjustment().set_value(0)
            self.changes += 1
        self.holder.set_child_visible(pinned)
        self.strip = 0
        if pinned:
            hw = self.holder.get_first_child()
            self.height = hw.measure(Gtk.Orientation.VERTICAL, w)[1]
            self.res = self.resolve(self.height)
            self.holder.allocate(w, self.height, -1,
                                 Gsk.Transform().translate(Graphene.Point().init(0, self.res[2])))
            va = self.holder.get_vadjustment()
            if va.get_value() != 0:
                self.fixes += 1
                va.set_value(0)
                self.holder.allocate(w, self.height, -1,
                                     Gsk.Transform().translate(Graphene.Point().init(0, self.res[2])))
            self.strip = self.height + self.res[2]
            ok, b = hw.compute_bounds(self)
            if hw.get_css_name() != 'header' or not hw.get_child_visible() or round(b.origin.y) != self.res[2]:
                self.bad += 1
            n = 0
            k = self.holder.get_first_child()
            while k:
                n += 1
                k = k.get_next_sibling()
            self.kids = max(self.kids, n)

    def do_snapshot(self, snap):
        w, h = self.get_width(), self.get_height()
        snap.push_clip(Graphene.Rect().init(0, self.strip, w, h - self.strip))
        self.snapshot_child(self.lv, snap)
        snap.pop()
        if self.strip > 0:
            self.snapshot_child(self.holder, snap)
        self.painted = (self.res, self.copy_label())


store = Gio.ListStore(item_type=Gtk.StringList)
for i, n in enumerate(SIZES):
    store.append(Gtk.StringList.new([f'S{i} row {j}' for j in range(n)]))
model = Gtk.NoSelection(model=Gtk.FlattenListModel(model=store))
rf = Gtk.SignalListItemFactory()
rf.connect('setup', lambda f, o: o.set_child(Gtk.Label(xalign=0)))
rf.connect('bind', lambda f, o: o.get_child().set_label(o.get_item().get_string()))
seen = []
hf = Gtk.SignalListItemFactory()
hf.connect('setup', lambda f, o: o.set_child(Gtk.Label(xalign=0)))
hf.connect('bind', lambda f, o: (o.get_child().set_label('Section %d' % o.get_item().get_string().split()[0].__hash__() if False else 'Section ' + o.get_item().get_string().split()[0]), seen.append((o.get_item().get_string(), o.get_start(), o.get_end(), o.get_n_items()))))
pin = None
lv = Gtk.ListView(model=model, factory=rf, header_factory=hf, css_classes=CLASSES)
sw = Gtk.ScrolledWindow(child=lv, hscrollbar_policy=Gtk.PolicyType.NEVER)
win = Gtk.Window(child=sw, default_width=360, default_height=294, decorated=False)
win.present()
loop = GLib.MainLoop()
adj = sw.get_vadjustment()
stat = dict(frames=0, late=0, wrong_label=0, pinned=0, focus_frames=0, focus_under_copy=0)
focus = list(range(60, 9, -1)) + list(range(10, 40))


def focus_changed(*a):
    if pin is None:
        return
    pin.focus_moved = True
    pin.queue_allocate()


win.connect('notify::focus-widget', focus_changed)
seq = [937] * 12 + [-413] * 20 + [7] * 40 + [-3000, 5000, -9000, 20000, -20000, 160]
state = dict(i=0, armed=False)


def truth():
    return pin.resolve(pin.height)


def tick(widget, clock):
    if state['i'] >= len(seq) + len(focus):
        GLib.timeout_add(300, finish)
        return False
    if state['i'] >= len(seq):
        pin.lv.scroll_to(focus[state['i'] - len(seq)], Gtk.ListScrollFlags.FOCUS, None)
        state['i'] += 1
        state['focus'] = True
        return True
    adj.set_value(adj.get_value() + seq[state['i']])
    state['i'] += 1
    state['armed'] = True
    return True


def after_paint(clock):
    if not state['armed']:
        return
    t = truth()
    if state.get('focus'):
        row = pin.focus_row()
        stat['focus_frames'] += 1
        if row is None or not row.get_child_visible() or round(row.compute_bounds(pin)[1].origin.y) < pin.strip:
            stat['focus_under_copy'] += 1
    stat['frames'] += 1
    if t and t[2] is not None:
        stat['pinned'] += 1
    if pin.painted is None or pin.painted[0] != t:
        stat['late'] += 1
    elif t and t[2] is not None and pin.painted[1] != 'Section S%d' % STARTS.index(t[0]):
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
    print('child of scrolled window:', type(sw.get_child()).__name__, 'copy height', pin.height,
          'most children of the copy', pin.kids, 'copy label', pin.copy_label())
    print('copy header off its place in', pin.bad, 'allocations; section changes', pin.changes,
          '; slowest allocation', pin.tmax, 'us, of which the copy at most', pin.tcopy, 'us; second allocations of the copy', pin.fixes,
          '; list moved for the focus', pin.moved)
    print('header binds (item, start, end, n-items), last 4:', seen[-4:])
    n = 0
    k = pin.holder.get_first_child()
    while k:
        n += 1
        if n < 4:
            ok, b = k.compute_bounds(pin)
            print('  copy child', type(k).__name__, k.get_child_visible(), round(b.origin.y), round(b.size.height))
        k = k.get_next_sibling()
    print('children of the copy now', n, 'copy allocation', pin.holder.get_width(), pin.holder.get_height())
    if len(sys.argv) > 1:
        snap = Gtk.Snapshot()
        Gtk.WidgetPaintable.new(win).snapshot(snap, 360, 294)
        node = snap.to_node()
        win.get_renderer().render_texture(node, Graphene.Rect().init(0, 0, 360, 294)).save_to_png(sys.argv[1])
    loop.quit()
    return False


def start():
    # the list has been on screen for half a second and has bound its headers: wrap it now
    global pin
    adj.set_value(1500)
    sw.set_child(None)
    pin = Pin(lv)
    sw.set_child(pin)
    win.get_frame_clock().connect('after-paint', after_paint)
    pin.add_tick_callback(tick)
    return False


GLib.timeout_add(500, start)
loop.run()
