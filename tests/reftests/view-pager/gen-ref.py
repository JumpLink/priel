#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ref.py -- writes X.ref.ui and X.ref.css for every row of the state table in
# docs/design/view-pager.md, from stock widgets only.
#
#   tests/reftests/view-pager/gen-ref.py
#
# The numbers are those of a 360 px wide window: the pager's offset in px, and the place of the
# switcher's buttons as measured there (docs/design/view-pager.md, "The indicator").
import os

HERE = os.path.dirname(os.path.abspath(__file__))

PAGES = (
    ('a', 'Recents', 'document-open-recent-symbolic'),
    ('b', 'Contacts', 'system-users-symbolic'),
    ('c', 'Keypad', 'input-dialpad-symbolic'),
)

# name: (comment, pages shown, (offset of the first shown page, of the second) or None,
#        switcher, hidden pages, (indicator x from the start edge, width) or None)
STATES = {
    'rest': ('the first page at rest above a stock bar', 'a', None, 'stock-bar', '', None),
    'dragging': ('first page, 120 px towards the second', 'ab', (120, 240), 'bar', '', (61, 100)),
    'dragging-previous': ('second page, 120 px back towards the first', 'ab', (240, 120), 'bar', '', (96, 100)),
    'landed': ('a settle that has reached the second page: a stock bar with that page selected', 'b', None, 'stock-bar-b', '', None),
    'skipping': ('first page, 120 px towards the third, the second is hidden', 'ac', (120, 240), 'bar', 'b', (113, 100)),
    'header-dragging': ('as dragging, with a wide switcher in the header bar', 'ab', (120, 240), 'header', '', (39, 114)),
    'bare-dragging': ('as dragging, with no switcher at all', 'ab', (120, 240), None, '', None),
}

HEAD = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
<!-- %s: %s -->
<!-- Written by gen-ref.py. Edit that, not this. -->
<interface>
'''

CSS_HEAD = '''/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* docs/design/view-pager.md, "CSS nodes and stylesheet". Written by gen-ref.py. Here .bin stands
 * for view-switcher-bin.sliding and .pager for view-pager. */
'''

CSS_BIN = '''.bin viewswitcher > button.toggle { transition: none; }
.bin viewswitcher > button.toggle:checked { background: transparent; box-shadow: none; }

.bin .indicator {
  background: color-mix(in srgb, currentColor 10%, transparent);
  border-radius: 9px;
}

@media (prefers-contrast: more) {
  .bin .indicator { box-shadow: inset 0 0 0 1px color-mix(in srgb, currentColor var(--border-opacity), transparent); }
}
'''


def model(hidden, selected=None):
    out = ['  <object class="AdwViewStack" id="model">']
    if selected:
        # An object property that names a later id is applied when the file has been read.
        out.append('    <property name="visible-child">model-%s</property>' % selected)
    for name, title, icon in PAGES:
        out += [
            '    <child>',
            '      <object class="AdwViewStackPage">',
            '        <property name="name">%s</property>' % name,
            '        <property name="title">%s</property>' % title,
            '        <property name="icon-name">%s</property>' % icon,
        ]
        if name in hidden:
            out.append('        <property name="visible">false</property>')
        out += [
            '        <property name="child"><object class="GtkBox" id="model-%s"/></property>' % name,
            '      </object>',
            '    </child>',
        ]
    out.append('  </object>')
    return out


def page(name, pad):
    title = dict((p[0], p[1]) for p in PAGES)[name]
    return [
        pad + '<object class="GtkLabel">',
        pad + '  <property name="label">%s</property>' % title,
        pad + '  <property name="xalign">0</property>',
        pad + '  <property name="margin-start">12</property>',
        pad + '  <property name="margin-end">12</property>',
        pad + '  <style><class name="title-2"/></style>',
        pad + '</object>',
    ]


def pager(shown, shifted, pad):
    out = [
        pad + '<object class="GtkBox">',
        pad + '  <property name="overflow">hidden</property>',
        pad + '  <style><class name="pager"/></style>',
        pad + '  <child>',
        pad + '    <object class="GtkBox">',
        pad + '      <property name="homogeneous">true</property>',
        pad + '      <property name="hexpand">true</property>',
        pad + '      <style><class name="pages"/>%s</style>' % ('<class name="shifted"/>' if shifted else ''),
    ]
    for name in shown:
        out.append(pad + '      <child>')
        out += page(name, pad + '        ')
        out.append(pad + '      </child>')
    out += [pad + '    </object>', pad + '  </child>', pad + '</object>']
    return out


def switcher_bin(inner, pad):
    out = [
        pad + '<object class="GtkOverlay">',
        pad + '  <style><class name="bin"/></style>',
        pad + '  <child>',
        pad + '    <object class="GtkBox">',
        pad + '      <child>',
        pad + '        <object class="GtkBox">',
        pad + '          <property name="halign">start</property>',
        pad + '          <style><class name="indicator"/></style>',
        pad + '        </object>',
        pad + '      </child>',
        pad + '    </object>',
        pad + '  </child>',
        pad + '  <child type="overlay">',
    ]
    out += [pad + '    ' + line for line in inner]
    out += [pad + '  </child>', pad + '</object>']
    return out


BAR = [
    '<object class="AdwViewSwitcherBar">',
    '  <property name="stack">model</property>',
    '  <property name="reveal">true</property>',
]
WIDE = [
    '<object class="AdwViewSwitcher">',
    '  <property name="stack">model</property>',
    '  <property name="policy">wide</property>',
]
MEASURE = ['  <layout><property name="measure">true</property></layout>']


def ui(name):
    comment, shown, shift, switcher, hidden, _ = STATES[name]
    out = []
    if switcher:
        out += model(hidden, 'b' if switcher == 'stock-bar-b' else None)
    out += [
        '  <object class="GtkBox" id="root">',
        '    <property name="orientation">vertical</property>',
        '    <child>',
        '      <object class="AdwToolbarView">',
        '        <property name="vexpand">true</property>',
    ]
    if switcher == 'header':
        out += [
            '        <child type="top">',
            '          <object class="AdwHeaderBar">',
            '            <property name="show-start-title-buttons">false</property>',
            '            <property name="show-end-title-buttons">false</property>',
            '            <property name="title-widget">',
        ]
        out += switcher_bin(WIDE + MEASURE + ['</object>'], '              ')
        out += ['            </property>', '          </object>', '        </child>']
    out.append('        <property name="content">')
    out += pager(shown, shift is not None, '          ')
    out.append('        </property>')
    if switcher in ('stock-bar', 'stock-bar-b'):
        out.append('        <child type="bottom">')
        out += ['          ' + line for line in BAR + ['</object>']]
        out.append('        </child>')
    elif switcher == 'bar':
        out.append('        <child type="bottom">')
        out += switcher_bin(BAR + MEASURE + ['</object>'], '          ')
        out.append('        </child>')
    out += ['      </object>', '    </child>', '  </object>', '</interface>']
    return HEAD % (name, comment) + '\n'.join(out) + '\n'


def css(name):
    _, _, shift, switcher, _, indicator = STATES[name]
    out = CSS_HEAD
    if indicator:
        x, width = indicator
        out += CSS_BIN
        out += '\n/* Where the widget puts the indicator in this state. */\n'
        out += '.bin .indicator { min-width: %dpx; }\n' % width
        if switcher == 'bar':
            out += '.bin .indicator { margin-top: 3px; margin-bottom: 3px; }\n'
        out += '.bin .indicator:dir(ltr) { margin-left: %dpx; }\n' % x
        # skipping: the bar's buttons are not exact mirrors at 360 px (182 and 79, not 181 and 78), so
        # the rounded interpolation in RTL is one pixel off the mirror of LTR.
        out += '.bin .indicator:dir(rtl) { margin-right: %dpx; }\n' % (x - 1 if name == 'skipping' else x)
    if shift:
        first, second = shift
        if indicator:
            out += '\n'
        out += '/* The seam\'s offset, which the widget applies as a transform. The minimum width keeps the\n'
        out += ' * box\'s request at 0 or more under the negative margins. */\n'
        out += '.pager > .pages.shifted { min-width: 360px; }\n'
        out += '.pager > .pages.shifted:dir(ltr) { margin-left: -%dpx; margin-right: -%dpx; }\n' % (first, second)
        out += '.pager > .pages.shifted:dir(rtl) { margin-left: -%dpx; margin-right: -%dpx; }\n' % (second, first)
    if not indicator and not shift:
        out += '/* Nothing: this state is stock. */\n'
    return out


for state in STATES:
    with open(os.path.join(HERE, state + '.ref.ui'), 'w') as f:
        f.write(ui(state))
    with open(os.path.join(HERE, state + '.ref.css'), 'w') as f:
        f.write(css(state))
