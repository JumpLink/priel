#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ui.py -- writes X.ui for the eight built states of docs/design/pinned-header.md, "States".
# The widgets are the real ones: tests/pinned-header-reftest.c fills the list's model and factories
# and puts the view into the state of the file's name, and X.ref.ui (gen-ref.py) is what it must
# equal. The four boxed- states are look only and have no widget.
#
#   tests/reftests/pinned-header/gen-ui.py
import os

HERE = os.path.dirname(os.path.abspath(__file__))

# name: (comment, list class, root class, container)
STATES = {
    'rest': ('the list at its start: nothing is pinned', 'rich-list', 'view', 'scrolled'),
    'pinned': ('202 px in: the header of B is held and the cue lies under it', 'rich-list', 'view', 'scrolled'),
    'handover': ('the header of C is 20 px below the top edge and has pushed the one of B 22 px out',
                 'rich-list', 'view', 'scrolled'),
    'plain': ('a list without a style class, held in B', None, 'view', 'scrolled'),
    'sidebar': ('a .navigation-sidebar list on a sidebar pane, held in B', 'navigation-sidebar',
                'sidebar-pane', 'scrolled'),
    'refresh-gap': ('the refresh view\'s holding gap open: the list lies lower, the header with it',
                    'rich-list', 'view', 'refresh'),
    'displaced-top': ('past the start, displaced 11 px', 'rich-list', 'view', 'scroll-view'),
    'displaced-end': ('past the end, displaced 11 px: the held header has left 11 px with the pane',
                      'rich-list', 'view', 'scroll-view'),
}

LIST = '''<object class="GtkListView" id="list">%s</object>'''
HEAD = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
<!-- %s: %s -->
<!-- Written by gen-ui.py. Edit that, not this. The model and factories are set by tests/pinned-header-reftest.c. -->
<interface>
  <object class="GtkBox" id="root">
    <property name="orientation">vertical</property>
    <style><class name="%s"/></style>
    <child>
'''


def widget(kind, cls):
    style = '<style><class name="%s"/></style>' % cls if cls else ''
    wrapper = ('<object class="PrielPinnedHeader" id="wrapper"><property name="child">%s</property></object>'
               % (LIST % style))
    if kind == 'scroll-view':
        return ('<object class="PrielScrollView" id="scrolled"><property name="hscrollbar-policy">never</property>'
                '<property name="vscrollbar-policy">external</property><property name="vexpand">true</property>'
                '<property name="child">%s</property></object>' % wrapper)
    scrolled = ('<object class="GtkScrolledWindow" id="scrolled"><property name="hscrollbar-policy">never</property>'
                '<property name="vscrollbar-policy">external</property><property name="vexpand">true</property>'
                '<property name="child">%s</property></object>' % wrapper)
    if kind == 'refresh':
        return '<object class="PrielRefreshView" id="view"><property name="vexpand">true</property><property name="child">%s</property></object>' % scrolled
    return scrolled


for name, (comment, cls, root, kind) in STATES.items():
    with open(os.path.join(HERE, name + '.ui'), 'w') as f:
        f.write(HEAD % (name, comment, root))
        f.write('      %s\n    </child>\n  </object>\n</interface>\n' % widget(kind, cls))
print('wrote', len(STATES), 'widgets')
