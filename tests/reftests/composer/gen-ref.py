#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ref.py -- writes X.ref.ui and X.ref.css for every row of the state table in
# docs/design/composer.md, from stock widgets only.
#
#   tests/reftests/composer/gen-ref.py
#
# The numbers are the spec's at 100 % text: a line is 18 px, the inset above and below it 8 px,
# so one line is 34 px and five lines are 106 px. Large text is a measuring test, not a reference.

import os
from xml.sax.saxutils import escape

HERE = os.path.dirname(os.path.abspath(__file__))

LINE = 18
INSET = max(6, (34 - LINE + 1) // 2)
FLOOR = LINE + 2 * INSET
CAP = 5 * LINE + 2 * INSET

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

/* docs/design/composer.md, "CSS nodes and stylesheet". Here .bar stands for composer-bar
 * and .entry for message-entry. */
.bar { padding: 6px; }
.entry:disabled { filter: opacity(var(--disabled-opacity)); }
.bar.focused {
  outline: 2px solid color-mix(in srgb, var(--accent-color) 50%, transparent);
  outline-offset: -1px;
}

@media (prefers-contrast: more) {
  .bar.focused { outline-color: color-mix(in srgb, var(--accent-color) 80%, transparent); }
}
'''

THREE = 'Low water is at 14:20.\nWe set off from the old jetty at noon.\nBring boots.'
EIGHT = '\n'.join(['Harbour office', 'Old jetty', 'Sluice gate', 'Lighthouse', 'Tide gauge',
                   'Ferry pier', 'Sea wall', 'Salt marsh'])


def button(icon, classes, sensitive=True):
    cls = ''.join('<class name="%s"/>' % c for c in classes)
    sens = '' if sensitive else '<property name="sensitive">false</property>'
    return ('<child><object class="GtkButton"><property name="icon-name">%s</property>'
            '<property name="valign">end</property>%s<style>%s</style></object></child>\n'
            % (icon, sens, cls))


def entry(text, hint, indent='        '):
    out = indent + '<child><object class="GtkOverlay"><property name="hexpand">true</property>'
    out += '<style><class name="entry"/></style>\n'
    out += indent + '  <property name="child"><object class="GtkScrolledWindow">\n'
    for prop, value in (('hscrollbar-policy', 'never'), ('vscrollbar-policy', 'external'),
                        ('propagate-natural-height', 'true'),
                        ('min-content-height', FLOOR), ('max-content-height', CAP)):
        out += indent + '    <property name="%s">%s</property>\n' % (prop, value)
    out += indent + '    <style><class name="undershoot-top"/><class name="undershoot-bottom"/></style>\n'
    out += indent + '    <property name="child"><object class="GtkTextView">\n'
    for prop, value in (('wrap-mode', 'word-char'), ('accepts-tab', 'false'),
                        ('cursor-visible', 'false'), ('top-margin', INSET),
                        ('bottom-margin', INSET), ('left-margin', 6), ('right-margin', 6)):
        out += indent + '      <property name="%s">%s</property>\n' % (prop, value)
    out += indent + '      <style><class name="inline"/></style>\n'
    if text:
        out += (indent + '      <property name="buffer"><object class="GtkTextBuffer">'
                '<property name="text">%s</property></object></property>\n' % escape(text))
    out += indent + '    </object></property>\n'
    out += indent + '  </object></property>\n'
    if hint:
        out += (indent + '  <child type="overlay"><object class="GtkLabel">'
                '<property name="label">%s</property><property name="xalign">0</property>'
                '<property name="valign">start</property><property name="ellipsize">end</property>'
                '<property name="can-target">false</property>'
                '<property name="margin-top">%d</property><property name="margin-start">6</property>'
                '<property name="margin-end">6</property>'
                '<style><class name="dimmed"/></style></object></child>\n' % (escape(hint), INSET))
    out += indent + '</object></child>\n'
    return out


def bar(text='', hint='Message', action='send', enabled=None, focused=False, status='',
        slots=False, sensitive=True):
    if enabled is None:
        enabled = bool(text.strip())
    out = '  <object class="GtkBox" id="root">\n    <property name="orientation">vertical</property>\n'
    out += '    <child><object class="GtkBox">\n'
    for prop, value in (('orientation', 'vertical'), ('spacing', 6), ('vexpand', 'true'),
                        ('valign', 'end'), ('margin-top', 6), ('margin-bottom', 12),
                        ('margin-start', 12), ('margin-end', 12)):
        out += '      <property name="%s">%s</property>\n' % (prop, value)
    if not sensitive:
        out += '      <property name="sensitive">false</property>\n'
    out += '      <style><class name="card"/><class name="bar"/>%s</style>\n' % (
        '<class name="focused"/>' if focused else '')
    out += '      <child><object class="GtkBox"><property name="spacing">6</property>\n'
    if slots:
        out += '        ' + button('list-add-symbolic', ['circular', 'flat'])
    out += entry(text, '' if text else hint)
    if slots:
        out += '        ' + button('face-smile-symbolic', ['circular', 'flat'])
    if action == 'send':
        out += '        ' + button('go-up-symbolic', ['circular', 'suggested-action'], enabled)
    else:
        out += '        ' + button('process-stop-symbolic', ['circular', 'destructive-action'])
    out += '      </object></child>\n'
    if status:
        out += ('      <child><object class="GtkLabel"><property name="label">%s</property>'
                '<property name="xalign">0</property><property name="wrap">true</property>'
                '<property name="margin-start">6</property><property name="margin-end">6</property>'
                '<style><class name="caption"/></style></object></child>\n' % escape(status))
    out += '    </object></child>\n  </object>\n'
    return out


def alone(text='', hint='Message'):
    out = '  <object class="GtkBox" id="root">\n    <property name="orientation">vertical</property>\n'
    out += '    <style><class name="view"/></style>\n'
    out += entry(text, '' if text else hint, indent='    ')
    out += '  </object>\n'
    return out


STATES = [
    ('empty', 'no text: the hint shows, Send is insensitive', bar()),
    ('one-line', 'one line of text: no hint, Send is sensitive', bar('On my way')),
    ('grown', 'three lines: the bar is 36 px higher, the button stays on the bottom line', bar(THREE)),
    ('capped', 'eight lines, view at the first: five show, the bottom edge is shaded', bar(EIGHT)),
    ('focused', 'the text has the keyboard focus: the ring is on the card', bar('On my way', focused=True)),
    ('other-action', 'the host has swapped in a destructive action; the text stays', bar('On my way', action='stop')),
    ('status', 'a status line under the row', bar(status='Not connected. The message is kept.')),
    ('slots', 'a start and an end child, three lines: both sit on the bottom line', bar(THREE, slots=True)),
    ('insensitive', 'the whole bar is insensitive', bar('On my way', sensitive=False)),
    ('entry-empty', 'a message entry on its own, empty: the hint and nothing else', alone()),
    ('entry-grown', 'a message entry on its own with three lines', alone(THREE)),
]

for state, what, body in STATES:
    with open(os.path.join(HERE, state + '.ref.ui'), 'w') as f:
        f.write(HEAD.format(state=state, what=what) + body + '</interface>\n')
    with open(os.path.join(HERE, state + '.ref.css'), 'w') as f:
        f.write(CSS)
