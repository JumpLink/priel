#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ref.py -- writes X.ref.ui and X.ref.css for every row of the state table in
# docs/design/selection-mode.md, from stock widgets only.
#
#   tests/reftests/selection-mode/gen-ref.py
#
# It also writes X.ui, the same list with PrielSelectionCheck and no state classes: the reftest puts
# the real widgets into the state through the gesture.
#
# A GtkRevealer with a GtkCheckButton.selection-mode stands for PrielSelectionCheck. The .ref.css
# repeats the rules of "CSS nodes and stylesheet" with `revealer` in place of `selection-check`.
import os
from xml.sax.saxutils import escape

HERE = os.path.dirname(os.path.abspath(__file__))

ROWS = (
    ('Harbour Office', '09:41', 'Berth 12 is free again',
     'The dredger left this morning, so you can bring the boat back after high water.'),
    ('Wiebke Tamsen', '09:12', 'Mudflat walk on Saturday',
     'Low water is at 14:20, so we set off from the old jetty at noon. Bring boots.'),
    ('Island Ferry', '08:30', 'Timetable change from Monday',
     'The 07:15 crossing leaves ten minutes earlier until the end of the month.'),
    ('Okke Brodersen', 'Yesterday', 'Your bike is ready',
     'New chain and both brake cables. Pick it up whenever the shop is open.'),
)

# name: (comment, form, mode on, selected rows, pressed row or None)
STATES = {
    'rest': ('the mode is off: every check is closed and costs no width', 'rich', False, (), None),
    'pressed': ('the mode is off and a finger is down on the second row', 'rich', False, (), 1),
    'entered': ('the long press on the second row has fired and the finger is still down', 'rich', True, (1,), 1),
    'selected': ('the mode is on with the second row selected', 'rich', True, (1,), None),
    'empty': ('the mode is on with no row selected', 'rich', True, (), None),
    'range': ('the mode is on with the second to the fourth row selected', 'rich', True, (1, 2, 3), None),
    'all': ('the mode is on with every row selected', 'rich', True, (0, 1, 2, 3), None),
    'boxed-rest': ('a boxed list of AdwActionRow, the mode off', 'boxed', False, (), None),
    'boxed-selected': ('a boxed list of AdwActionRow, the mode on, the second row selected', 'boxed', True, (1,), None),
    'plain-rest': ('a plain list, the mode off', 'plain', False, (), None),
    'plain-selected': ('a plain list, the mode on, the second row selected', 'plain', True, (1,), None),
    'list-view-selected': ('a GtkListView, the mode on, the second item selected', 'list-view', True, (1,), None),
}

SPDX_UI = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
'''

CSS_HEAD = '''/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Written by gen-ref.py. docs/design/selection-mode.md, "CSS nodes and stylesheet": here
 * `revealer` stands for selection-check and its revealer in one widget. */
'''

CSS_GRID = '''grid > revealer > checkbutton:dir(ltr) { margin-right: 12px; }
grid > revealer > checkbutton:dir(rtl) { margin-left: 12px; }
'''

CSS_BOXED = '''row.has-selection-check > box.header:dir(ltr) { margin-left: 0; }
row.has-selection-check > box.header:dir(rtl) { margin-right: 0; }
row.has-selection-check > box.header > .prefixes > revealer > checkbutton:dir(ltr) { margin-left: 12px; }
row.has-selection-check > box.header > .prefixes > revealer > checkbutton:dir(rtl) { margin-right: 12px; }
row.has-selection-check > box.header > .prefixes > revealer + *:dir(ltr) { margin-left: 6px; }
row.has-selection-check > box.header > .prefixes > revealer + *:dir(rtl) { margin-right: 6px; }
'''

CSS_STATE = '''
/* "States": a .ui file cannot set GTK_STATE_FLAG_SELECTED or GTK_STATE_FLAG_ACTIVE on a row of
 * a GtkListBox, so these classes carry the stock colours of row:selected, row.activatable:active
 * and row:selected:active of a list (_colors.scss:274-278). */
list > row.selected { background-color: color-mix(in srgb, var(--accent-bg-color) 25%, transparent); }
list > row.activatable.pressed { background-color: color-mix(in srgb, currentColor 8%, transparent); }
list > row.selected.pressed { background-color: color-mix(in srgb, var(--accent-bg-color) 39%, transparent); }
'''


def prop(name, value):
    return '<property name="%s">%s</property>' % (name, escape(value))


REAL = False


def check(on, checked, binding=''):
    if REAL:
        return '<object class="PrielSelectionCheck"/>'
    return ('<object class="GtkRevealer">' + prop('transition-type', 'slide-right')
            + prop('reveal-child', 'true' if on else 'false')
            + '<property name="child"><object class="GtkCheckButton">' + prop('valign', 'center')
            + prop('can-target', 'false') + prop('focusable', 'false')
            + (binding or prop('active', 'true' if checked else 'false'))
            + '<style><class name="selection-mode"/></style></object></property></object>')


def avatar(name):
    return ('<object class="AdwAvatar">' + prop('size', '32') + prop('text', name)
            + prop('show-initials', 'true') + prop('valign', 'center') + '</object>')


def label(text, classes, extra=''):
    return ('<object class="GtkLabel">' + prop('label', text) + prop('xalign', '0')
            + prop('ellipsize', 'end') + extra + '<style>'
            + ''.join('<class name="%s"/>' % c for c in classes) + '</style></object>')


def classes(names):
    return '<style>' + ''.join('<class name="%s"/>' % c for c in names) + '</style>' if names else ''


def grid(first, second):
    return ('<object class="GtkGrid">\n'
            '                  <child>' + first + '</child>\n'
            '                  <child>' + second + '</child>\n'
            '                </object>')


def rich_content(row):
    name, time, subject, text = row
    return ('<object class="GtkBox">' + prop('spacing', '12') + prop('hexpand', 'true')
            + '<child>' + avatar(name) + '</child>'
            + '<child><object class="GtkBox">' + prop('orientation', 'vertical') + prop('spacing', '3')
            + prop('hexpand', 'true') + prop('valign', 'center')
            + '<child><object class="GtkBox">' + prop('spacing', '6')
            + '<child>' + label(name, ('heading',), prop('hexpand', 'true')) + '</child>'
            + '<child>' + label(time, ('caption', 'dimmed', 'numeric')) + '</child>'
            + '</object></child>'
            + '<child>' + label(subject, ('heading',)) + '</child>'
            + '<child>' + label(text, ('caption', 'dimmed')) + '</child>'
            + '</object></child></object>')


def list_box(form, on, selected, pressed):
    out = ['        <object class="GtkListBox">', '          ' + prop('selection-mode', 'none')]
    if form == 'rich':
        out.append('          <style><class name="rich-list"/></style>')
    elif form == 'boxed':
        out.append('          ' + prop('margin-top', '12') + prop('margin-bottom', '12')
                   + prop('margin-start', '12') + prop('margin-end', '12') + prop('valign', 'start'))
        out.append('          <style><class name="boxed-list"/></style>')
    for i, row in enumerate(ROWS):
        state = [] if REAL else (['selected'] if i in selected else []) + (['pressed'] if i == pressed else [])
        out.append('            <child>')
        if form == 'boxed':
            out.append('              <object class="AdwActionRow">' + prop('title', row[0])
                       + prop('subtitle', row[2]) + prop('activatable', 'true')
                       + classes(([] if REAL else ['has-selection-check']) + state))
            # adw_action_row_add_prefix prepends, so the check is added last to come first
            out.append('                <child type="prefix">' + avatar(row[0]) + '</child>')
            out.append('                <child type="prefix">' + check(on, i in selected) + '</child>')
            out.append('              </object>')
        else:
            content = rich_content(row) if form == 'rich' else label(row[0], (), prop('hexpand', 'true'))
            out.append('              <object class="GtkListBoxRow">' + classes(state) + '<property name="child">')
            out.append('                ' + grid(check(on, i in selected), content))
            out.append('              </property></object>')
        out.append('            </child>')
    out.append('        </object>')
    return '\n'.join(out)


def list_view(on, selected):
    # GtkMultiSelection has no property a .ui file could select an item with. GtkSingleSelection
    # has one, and its selected row is the same GTK_STATE_FLAG_SELECTED on the same node.
    bound = '<binding name="active"><lookup name="selected">GtkListItem</lookup></binding>'
    name = '<binding name="%s"><lookup name="string" type="GtkStringObject"><lookup name="item">GtkListItem</lookup></lookup></binding>'
    template = ('<?xml version="1.0" encoding="UTF-8"?>\n<interface><template class="GtkListItem">'
                '<property name="child">' + grid(
                    check(on, False, bound),
                    '<object class="GtkBox">' + prop('spacing', '12') + prop('hexpand', 'true')
                    + '<child><object class="AdwAvatar">' + prop('size', '32') + prop('show-initials', 'true')
                    + prop('valign', 'center') + name % 'text' + '</object></child>'
                    + '<child><object class="GtkLabel">' + prop('xalign', '0') + prop('ellipsize', 'end')
                    + prop('hexpand', 'true') + name % 'label'
                    + '<style><class name="heading"/></style></object></child></object>')
                + '</property></template></interface>')
    items = ''.join('<item>%s</item>' % escape(r[0]) for r in ROWS)
    return '\n'.join([
        '        <object class="GtkListView">',
        '          <style><class name="rich-list"/></style>',
        '          <property name="model"><object class="%s">' % ('GtkMultiSelection' if REAL else 'GtkSingleSelection'),
        '            ' + ('' if REAL else prop('autoselect', 'false') + prop('can-unselect', 'true')),
        '            <property name="model"><object class="GtkStringList"><items>' + items + '</items></object></property>',
        '            ' + ('' if REAL else prop('selected', str(selected[0]))),
        '          </object></property>',
        '          <property name="factory"><object class="GtkBuilderListItemFactory">',
        '            <property name="bytes"><![CDATA[' + template + ']]></property>',
        '          </object></property>',
        '        </object>',
    ])


def write(name, comment, form, on, selected, pressed):
    global REAL
    for REAL in (False, True):
        write_one(name, comment, form, on, selected, pressed)


def write_one(name, comment, form, on, selected, pressed):
    body = list_view(on, selected) if form == 'list-view' else list_box(form, on, selected, pressed)
    ui = (SPDX_UI + '<!-- %s: %s -->\n' % (name, comment) + '<interface>\n'
          '  <object class="GtkBox" id="root">\n'
          '    <property name="orientation">vertical</property>\n'
          + ('' if form == 'boxed' else '    <style><class name="view"/></style>\n') +
          '    <child>\n'
          '      <object class="GtkScrolledWindow">\n'
          '        <property name="hscrollbar-policy">never</property>\n'
          '        <property name="vscrollbar-policy">external</property>\n'
          '        <property name="vexpand">true</property>\n'
          '        <property name="child">\n' + body + '\n'
          '        </property>\n'
          '      </object>\n'
          '    </child>\n'
          '  </object>\n'
          '</interface>\n')
    css = CSS_HEAD + (CSS_BOXED if form == 'boxed' else CSS_GRID)
    if form != 'list-view':
        css += CSS_STATE
    if REAL:
        with open(os.path.join(HERE, name + '.ui'), 'w') as f:
            f.write(ui)
        return
    with open(os.path.join(HERE, name + '.ref.ui'), 'w') as f:
        f.write(ui)
    with open(os.path.join(HERE, name + '.ref.css'), 'w') as f:
        f.write(css)


for name, state in STATES.items():
    write(name, *state)
