#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ref.py -- writes X.ref.ui and X.ref.css for every row of the state table in
# docs/design/pinned-header.md, from stock widgets only.
#
#   tests/reftests/pinned-header/gen-ref.py
#
# A GtkBox with the CSS name `listview` and boxes named `header` and `row` stand for the list, so
# the stock rules `listview > header` and `listview > row` apply unchanged. The pinned copy is a
# second such box in a GtkScrolledWindow of the strip's height, and the list below it is a
# GtkScrolledWindow whose value is the list's value plus the strip. Its stock `undershoot-top`
# class draws the cue. The .ref.css repeats the rules of "CSS nodes and stylesheet".
import os
from xml.sax.saxutils import escape

HERE = os.path.dirname(os.path.abspath(__file__))

SECTIONS = (
    ('A', ('Anke Petersen', 'Arne Jacobs')),
    ('B', ('Birte Hansen', 'Bosse Lührs', 'Brar Nissen', 'Britta Claasen', 'Broder Ipsen')),
    ('C', ('Carsten Thode', 'Christine Wulf', 'Claas Detlefsen')),
    ('D', ('Dirk Paulsen', 'Dörte Feddersen', 'Dagmar Sievers', 'Detlef Ketelsen', 'Dora Lorenzen',
           'Dierk Momsen')),
    ('E', ('Eike Carstens', 'Elke Thomsen', 'Enno Friedrichs', 'Erk Bahnsen')),
)
GROUPS = (
    ('Harbour', ('Berths', 'Tide tables', 'Harbour dues', 'Slipway')),
    ('Ferry', ('Timetable', 'Tickets', 'Bicycles', 'Freight', 'Delays', 'Winter service')),
    ('Island', ('Paths', 'Bird hides', 'Lighthouse', 'Shops', 'Doctor')),
)
VIEW_H = 294
GAP = 48        # refresh-view.md, "Holding gap"
DISPLACED = 11  # scroll-view.md, the displacement of a 400 px overdrag

# name: (comment, form, list value, strip in px or None when nothing is pinned, pinned section, extra)
STATES = {
    'rest': ('the list at its start: nothing is pinned and the first header is the list\'s own',
             'rich-list', 0, None, 0, None),
    'pinned': ('202 px into the list: the header of B is held and the cue lies under it',
               'rich-list', 202, 42, 1, None),
    'handover': ('the header of C is 20 px below the top edge and has pushed the one of B 22 px out',
                 'rich-list', 400, 20, 1, None),
    'plain': ('a list without a style class, held in B', '', 150, 42, 1, None),
    'sidebar': ('a .navigation-sidebar list on a sidebar pane, held in B', 'navigation-sidebar', 150, 42, 1,
                None),
    'refresh-gap': ('the 48 px holding gap of the refresh view: the list lies lower, the header with it',
                    'rich-list', 0, None, 0, 'gap'),
    'displaced-top': ('past the start, displaced 11 px: the pane lies lower, the header with it',
                      'rich-list', 0, None, 0, 'top'),
    'displaced-end': ('past the end, displaced 11 px: the held header has left 11 px with the pane',
                      'rich-list', 99999, 42 - DISPLACED, 3, 'end'),
    'boxed-first': ('look only. Boxed page, 40 px in: the first card\'s upper edge is cut straight',
                    'boxed', 40, 30, 0, None),
    'boxed-middle': ('look only. Boxed page, 120 px in: rows of the first card pass under its title',
                     'boxed', 120, 30, 0, None),
    'boxed-last': ('look only. Boxed page, 190 px in: the last row keeps both of its corners',
                   'boxed', 190, 30, 0, None),
    'boxed-separate': ('look only. .boxed-list-separate, 120 px in: every row is its own card',
                       'boxed-separate', 120, 30, 0, None),
}

HEAD = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
<!-- %s: %s -->
<interface>
  <object class="GtkBox" id="root">
    <property name="orientation">vertical</property>
    <style><class name="%s"/></style>
'''
CSS = '''/* SPDX-FileCopyrightText: 2026 Pascal Garber */
/* SPDX-License-Identifier: MIT */
/* %s: the rules of docs/design/pinned-header.md, "CSS nodes and stylesheet", on stock nodes */
.pinned { padding: 0; margin: 0; border: none; border-radius: 0; box-shadow: none; }
.pinned-strip { padding: 6px 12px; }
'''


def classes(names):
    names = [n for n in names if n]
    return '<style>%s</style>' % ''.join('<class name="%s"/>' % n for n in names) if names else ''


def named(name, text):
    return ('<child><object class="GtkBox"><property name="css-name">%s</property>'
            '<child><object class="GtkLabel"><property name="label">%s</property>'
            '<property name="xalign">0</property><property name="hexpand">true</property>'
            '<property name="ellipsize">end</property></object></child></object></child>\n'
            % (name, escape(text)))


def listview(form, kids, pinned=False):
    return ('<object class="GtkBox"><property name="css-name">listview</property>'
            '<property name="orientation">vertical</property>%s\n%s</object>'
            % (classes(['view' if form != 'navigation-sidebar' else '', form, 'pinned' if pinned else '']),
               kids))


def scrolled(child, value, height=None, cue=False, more=''):
    return ('''    <child>
      <object class="GtkScrolledWindow">
        <property name="hscrollbar-policy">never</property>
        <property name="vscrollbar-policy">external</property>
        %s%s%s
        <property name="vadjustment"><object class="GtkAdjustment"><property name="upper">99999</property><property name="page-size">%d</property><property name="value">%d</property></object></property>
        <property name="child">
%s
        </property>
      </object>
    </child>
''' % ('<property name="height-request">%d</property>' % height if height else
       '<property name="vexpand">true</property>',
       more, classes(['undershoot-top']) if cue else '', height or VIEW_H, value, child))


def page(separate):
    out = ['<object class="GtkBox"><property name="orientation">vertical</property>'
           '<property name="spacing">24</property><property name="margin-top">24</property>'
           '<property name="margin-bottom">24</property><property name="margin-start">12</property>'
           '<property name="margin-end">12</property>\n']
    for title, rows in GROUPS:
        out.append('<child><object class="GtkBox"><property name="orientation">vertical</property>'
                   '<property name="spacing">6</property>\n'
                   '<child><object class="GtkLabel"><property name="label">%s</property>'
                   '<property name="xalign">0</property><style><class name="heading"/></style></object></child>\n'
                   '<child><object class="GtkListBox"><property name="selection-mode">none</property>'
                   '<property name="can-focus">false</property>%s\n'
                   % (title, classes(['boxed-list-separate' if separate else 'boxed-list'])))
        for r in rows:
            out.append('<child><object class="GtkListBoxRow"><property name="height-request">50</property>'
                       '<property name="child"><object class="GtkLabel"><property name="label">%s</property>'
                       '<property name="xalign">0</property><property name="margin-start">12</property>'
                       '</object></property></object></child>\n' % escape(r))
        out.append('</object></child></object></child>\n')
    out.append('</object>')
    return ''.join(out)


def build(name):
    comment, form, value, strip, section, extra = STATES[name]
    boxed = form.startswith('boxed')
    out = [HEAD % (name, comment, 'sidebar-pane' if form == 'navigation-sidebar' else
                   '' if boxed else 'view')]
    if boxed:
        out[0] = out[0].replace('    <style><class name=""/></style>\n', '')
    if extra == 'gap':
        out.append('    <child><object class="AdwBin"><property name="height-request">%d</property>'
                   '<property name="child"><object class="GtkImage"><property name="pixel-size">24</property>'
                   '<property name="halign">center</property><property name="valign">center</property>'
                   '<property name="paintable"><object class="AdwSpinnerPaintable"/></property>'
                   '</object></property></object></child>\n' % GAP)
    if strip:
        if boxed:
            copy = ('<object class="GtkBox"><style><class name="pinned-strip"/></style>'
                    '<child><object class="GtkLabel"><property name="label">%s</property>'
                    '<property name="xalign">0</property><style><class name="heading"/></style>'
                    '</object></child></object>' % GROUPS[section][0])
            full = 30
        else:
            copy = listview(form, named('header', SECTIONS[section][0]), pinned=True)
            full = 42
        out.append(scrolled(copy, full - strip, height=strip))
    if boxed:
        content = page(form == 'boxed-separate')
    else:
        content = listview(form, ''.join(named('header', letter) + ''.join(named('row', r) for r in rows)
                                         for letter, rows in SECTIONS))
    more = ''
    if extra == 'top':
        more = '<property name="margin-top">%d</property>' % DISPLACED
    if extra == 'end':
        more = '<property name="margin-bottom">%d</property>' % DISPLACED
    out.append(scrolled(content, value + (strip or 0), cue=bool(strip), more=more))
    out.append('  </object>\n</interface>\n')
    return ''.join(out)


for name in STATES:
    with open(os.path.join(HERE, name + '.ref.ui'), 'w') as f:
        f.write(build(name))
    with open(os.path.join(HERE, name + '.ref.css'), 'w') as f:
        f.write(CSS % name)
print('wrote', len(STATES), 'references')
