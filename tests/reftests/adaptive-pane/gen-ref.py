#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ref.py -- writes X.ref.ui and X.ref.css for the rows of the state table in
# docs/design/adaptive-pane.md that have a picture, from stock widgets only.
#
#   tests/reftests/adaptive-pane/gen-ref.py
#
# Only the inline presentation has references. The sheet and the dialog are an AdwDialog in the
# widget too, so a picture would compare AdwDialog with itself; the spec holds them to its
# geometry table by a measuring test. The inline pane carries the classes AdwOverlaySplitView
# puts on an end sidebar. The widget requests 360 sp for it in its own measure and has no
# stylesheet rule; .pane with a minimum width of 360 px stands in for that at 100 % text.

import os

HERE = os.path.dirname(os.path.abspath(__file__))

HEAD = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
<!-- {state}: {what} -->
<interface>
'''

CSS = '''/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* docs/design/adaptive-pane.md, "CSS nodes and stylesheet". The widget has no rule of its own:
 * .pane stands for the 360 sp that adaptive-pane requests for its toolbar view, at 100 % text. */
.pane { min-width: 360px; }
'''

MAIN = ('    <child><object class="GtkLabel"><property name="label">Harbour</property>'
        '<property name="hexpand">true</property><property name="vexpand">true</property>'
        '</object></child>\n')


def pane(rows):
    out = '    <child><object class="AdwToolbarView">\n'
    out += '      <style><class name="pane"/><class name="sidebar-pane"/><class name="end"/></style>\n'
    out += '      <child type="top"><object class="AdwHeaderBar">\n'
    out += '        <property name="show-start-title-buttons">false</property>\n'
    out += '        <property name="show-end-title-buttons">false</property>\n'
    out += ('        <property name="title-widget"><object class="AdwWindowTitle">'
            '<property name="title">Berth 12</property></object></property>\n')
    out += ('        <child type="end"><object class="GtkButton">'
            '<property name="icon-name">window-close-symbolic</property>'
            '<style><class name="flat"/></style></object></child>\n')
    out += '      </object></child>\n'
    out += '      <property name="content"><object class="GtkScrolledWindow">\n'
    out += '        <property name="hscrollbar-policy">never</property>\n'
    out += '        <property name="child"><object class="GtkListBox">\n'
    for prop, value in (('selection-mode', 'none'), ('valign', 'start'), ('margin-top', 12),
                        ('margin-bottom', 12), ('margin-start', 12), ('margin-end', 12)):
        out += '          <property name="%s">%s</property>\n' % (prop, value)
    out += '          <style><class name="boxed-list"/></style>\n'
    for i in range(rows):
        out += ('          <child><object class="AdwActionRow">'
                '<property name="title">Mooring %d</property></object></child>\n' % (i + 1))
    out += '        </object></property>\n'
    out += '      </object></property>\n'
    out += '    </object></child>\n'
    return out


def window(*children):
    return '  <object class="GtkBox" id="root">\n' + ''.join(children) + '  </object>\n'


STATES = [
    ('closed', 'nothing presented: the main view has the whole width', window(MAIN)),
    ('inline', 'inline at 1024 px: the main view is 664 px, the pane 360 px with a 1 px border',
     window(MAIN, pane(4))),
    ('inline-long', 'inline, forty rows: the content scrolls under the pane header',
     window(MAIN, pane(40))),
]

for state, what, body in STATES:
    with open(os.path.join(HERE, state + '.ref.ui'), 'w') as f:
        f.write(HEAD.format(state=state, what=what) + body + '</interface>\n')
    with open(os.path.join(HERE, state + '.ref.css'), 'w') as f:
        f.write(CSS)
