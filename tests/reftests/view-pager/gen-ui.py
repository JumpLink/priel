#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ui.py -- writes X.ui for every state of gen-ref.py: the same pages and switcher, with the
# two widgets in place of the references' boxes (docs/design/view-pager.md, "Every state").
#
#   tests/reftests/view-pager/gen-ui.py
#
# view-pager-reftest puts the pager into the state named by the file through the seam.
import os

HERE = os.path.dirname(os.path.abspath(__file__))

PAGES = (
    ('a', 'Recents', 'document-open-recent-symbolic'),
    ('b', 'Contacts', 'system-users-symbolic'),
    ('c', 'Keypad', 'input-dialpad-symbolic'),
)

# name: (comment, switcher, bins at all)
STATES = {
    'rest': ('the first page at rest above a stock bar', None),
    'dragging': ('first page, 120 px towards the second', 'bar'),
    'dragging-previous': ('second page, 120 px back towards the first', 'bar'),
    'landed': ('a settle to the second page, run to its end', 'bar'),
    'skipping': ('first page, 120 px towards the third, the second is hidden', 'bar'),
    'header-dragging': ('as dragging, with a wide switcher in the header bar', 'header'),
    'bare-dragging': ('as dragging, with no switcher at all', None),
}

HEAD = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
<!-- %s: %s -->
<!-- Written by gen-ui.py. Edit that, not this. -->
<interface>
'''


def pages(pad):
    out = []
    for name, title, icon in PAGES:
        out += [
            pad + '<child>',
            pad + '  <object class="AdwViewStackPage" id="page-%s">' % name,
            pad + '    <property name="name">%s</property>' % name,
            pad + '    <property name="title">%s</property>' % title,
            pad + '    <property name="icon-name">%s</property>' % icon,
            pad + '    <property name="child">',
            pad + '      <object class="GtkLabel" id="child-%s">' % name,
            pad + '        <property name="label">%s</property>' % title,
            pad + '        <property name="xalign">0</property>',
            pad + '        <property name="margin-start">12</property>',
            pad + '        <property name="margin-end">12</property>',
            pad + '        <style><class name="title-2"/></style>',
            pad + '      </object>',
            pad + '    </property>',
            pad + '  </object>',
            pad + '</child>',
        ]
    return out


def bin_(inner, pad):
    out = [pad + '<object class="PrielViewSwitcherBin" id="bin">',
           pad + '  <property name="pager">pager</property>',
           pad + '  <property name="child">']
    out += [pad + '    ' + line for line in inner]
    return out + [pad + '  </property>', pad + '</object>']


BAR = ['<object class="AdwViewSwitcherBar">',
       '  <property name="stack">stack</property>',
       '  <property name="reveal">true</property>', '</object>']
WIDE = ['<object class="AdwViewSwitcher">',
        '  <property name="stack">stack</property>',
        '  <property name="policy">wide</property>', '</object>']


def ui(name):
    comment, switcher = STATES[name]
    out = ['  <object class="GtkBox" id="root">',
           '    <property name="orientation">vertical</property>',
           '    <child>',
           '      <object class="AdwToolbarView">',
           '        <property name="vexpand">true</property>']
    if switcher == 'header':
        out += ['        <child type="top">',
                '          <object class="AdwHeaderBar">',
                '            <property name="show-start-title-buttons">false</property>',
                '            <property name="show-end-title-buttons">false</property>',
                '            <property name="title-widget">']
        out += bin_(WIDE, '              ')
        out += ['            </property>', '          </object>', '        </child>']
    out += ['        <property name="content">',
            '          <object class="PrielViewPager" id="pager">',
            '            <property name="stack">',
            '              <object class="AdwViewStack" id="stack">']
    out += pages('                ')
    out += ['              </object>', '            </property>', '          </object>',
            '        </property>']
    if name == 'rest':
        out += ['        <child type="bottom">'] + ['          ' + l for l in BAR] + ['        </child>']
    elif switcher == 'bar':
        out += ['        <child type="bottom">'] + bin_(BAR, '          ') + ['        </child>']
    out += ['      </object>', '    </child>', '  </object>', '</interface>']
    return HEAD % (name, comment) + '\n'.join(out) + '\n'


for state in STATES:
    with open(os.path.join(HERE, state + '.ui'), 'w') as f:
        f.write(ui(state))
