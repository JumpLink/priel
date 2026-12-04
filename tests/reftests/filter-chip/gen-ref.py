#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ref.py -- writes X.ref.ui and X.ref.css for every row of the state table in
# docs/design/filter-chip.md, from stock widgets only.
#
#   tests/reftests/filter-chip/gen-ref.py
#
# A chip is a GtkOverlay with a GtkToggleButton as its child and a flat circular GtkButton laid
# over the toggle's end padding. In the stylesheet .chip stands for filter-chip, and .ring for
# the keyboard focus a .ui file cannot give. The numbers are the spec's at 100 % text: a chip is
# 34 px high, 12 px of padding at the sides, 37 px at the end of a removable one.

import os
from xml.sax.saxutils import escape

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

/* docs/design/filter-chip.md, "CSS nodes and stylesheet". Here .chip stands for filter-chip,
 * and .ring for :focus:focus-visible on a selected chip. */
.chip > button.toggle { padding: 5px 12px; border-radius: 9999px; }
.chip.removable > button.toggle:dir(ltr) { padding-right: 37px; }
.chip.removable > button.toggle:dir(rtl) { padding-left: 37px; }

.chip > button.toggle:checked {
  background-color: var(--accent-bg-color);
  color: var(--accent-fg-color);
  box-shadow: none;
  outline-offset: 5px;
}
.chip > button.toggle:checked:hover {
  background-image: image(color-mix(in srgb, currentColor 10%, transparent));
}
.chip > button.toggle:checked:active { background-image: image(RGB(0 0 6 / 20%)); }
.chip > button.toggle:checked + button { color: var(--accent-fg-color); }

.chip.ring > button.toggle:checked {
  outline: 2px solid color-mix(in srgb, var(--accent-color) 50%, transparent);
  outline-offset: 1px;
}

@media (prefers-contrast: more) {
  .chip.ring > button.toggle:checked {
    outline-color: color-mix(in srgb, var(--accent-color) 80%, transparent);
  }
}
'''

LONG = 'Everything the harbour office sent since the dredger left the old jetty'


def chip(text, selected=False, removable=False, ring=False, sensitive=True, indent='      '):
    classes = ['chip'] + (['removable'] if removable else []) + (['ring'] if ring else [])
    out = indent + '<child><object class="GtkOverlay">\n'
    out += indent + '  <property name="halign">start</property>\n'
    if not sensitive:
        out += indent + '  <property name="sensitive">false</property>\n'
    out += indent + '  <style>%s</style>\n' % ''.join('<class name="%s"/>' % c for c in classes)
    out += indent + '  <property name="child"><object class="GtkToggleButton">\n'
    if selected:
        out += indent + '    <property name="active">true</property>\n'
    out += (indent + '    <property name="child"><object class="GtkLabel">'
            '<property name="label">%s</property><property name="ellipsize">end</property></object></property>\n' % escape(text))
    out += indent + '  </object></property>\n'
    if removable:
        out += (indent + '  <child type="overlay"><object class="GtkButton">'
                '<property name="icon-name">window-close-symbolic</property>'
                '<property name="halign">end</property><property name="valign">center</property>'
                '<property name="can-focus">false</property>'
                '<style><class name="flat"/><class name="circular"/></style></object></child>\n')
    out += indent + '</object></child>\n'
    return out


def row(*chips, wrap=True):
    out = '  <object class="GtkBox" id="root">\n    <property name="orientation">vertical</property>\n'
    if wrap:
        out += '    <child><object class="AdwWrapBox">\n'
        props = (('child-spacing', 6), ('line-spacing', 6))
    else:
        out += '    <child><object class="GtkBox">\n'
        props = (('orientation', 'vertical'),)
    for prop, value in props + (('valign', 'start'), ('margin-top', 12), ('margin-start', 12),
                                ('margin-end', 12)):
        out += '      <property name="%s">%s</property>\n' % (prop, value)
    out += ''.join(chips)
    out += '    </object></child>\n  </object>\n'
    return out


STATES = [
    ('unselected', 'a chip that is off: a raised pill', row(chip('Unread'))),
    ('selected', 'a chip that is on: the accent fill', row(chip('Unread', True))),
    ('removable', 'off, with the remove button in the end cap', row(chip('Assigned to me', False, True))),
    ('selected-removable', 'on, with the remove button in the accent foreground',
     row(chip('Assigned to me', True, True))),
    ('selected-focused', 'on, with the keyboard focus: the ring sits 1 px outside the fill',
     row(chip('Unread', True, ring=True))),
    ('insensitive', 'an off and an on chip, both insensitive',
     row(chip('Unread', sensitive=False), chip('Assigned to me', True, True, sensitive=False))),
    ('long', 'a label wider than its place ends in an ellipsis: the chip is 336 px in a plain box',
     row(chip(LONG, True, True), wrap=False)),
    ('row', 'four chips in a wrap box at 360 px: two lines, 6 px between chips and lines',
     row(chip('Unread'), chip('Flagged', True), chip('Assigned to me', False, True),
         chip('Without done', True, True))),
]

for state, what, body in STATES:
    with open(os.path.join(HERE, state + '.ref.ui'), 'w') as f:
        f.write(HEAD.format(state=state, what=what) + body + '</interface>\n')
    with open(os.path.join(HERE, state + '.ref.css'), 'w') as f:
        f.write(CSS)
