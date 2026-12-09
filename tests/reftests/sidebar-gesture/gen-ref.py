#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ref.py -- writes X.ref.ui and X.ref.css for every row of the state table in
# docs/design/sidebar-gesture.md, from stock widgets only.
#
#   tests/reftests/sidebar-gesture/gen-ref.py
#
# closed, open and docked are an AdwOverlaySplitView set through its public properties. half-open
# cannot be: the open fraction has no public setter (the spec's finding 2). Its reference is the
# same picture composed by hand: the content, the sidebar pane shifted out by half its width, and
# the three nodes AdwShadowHelper draws at the pane's inner edge, with the values of
# libadwaita's `transition-shadows` mixin (_drawing.scss:113-144, 1.10.0). The pane is 280 px,
# the collapsed width in any window from 280 px on at 100 % text.

import os

HERE = os.path.dirname(os.path.abspath(__file__))

HEAD = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
<!-- {state}: {what} -->
<interface>
'''

LICENSE = '''/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

'''

STOCK_CSS = LICENSE + '''/* docs/design/sidebar-gesture.md, "CSS nodes and stylesheet": no rule. The split view draws itself. */
'''

HALF_CSS = LICENSE + '''/* docs/design/sidebar-gesture.md, "CSS nodes and stylesheet". What AdwOverlaySplitView allocates at
 * an open fraction of 0.5 (adw-overlay-split-view.c:657-704) and what its stylesheet draws there
 * (_drawing.scss:113-144), written out because the fraction has no public setter. */
.sg-pane { min-width: 280px; }
.sg-pane:dir(ltr) { margin-left: -140px; }
.sg-pane:dir(rtl) { margin-right: -140px; }

.sg-dimming { background: var(--shade-color); opacity: 0.5; }
.sg-dimming:dir(ltr), .sg-shadow:dir(ltr), .sg-border:dir(ltr) { margin-left: 140px; }
.sg-dimming:dir(rtl), .sg-shadow:dir(rtl), .sg-border:dir(rtl) { margin-right: 140px; }

.sg-shadow { min-width: 56px; }
.sg-shadow:dir(ltr) {
  background-image:
    linear-gradient(to right,
                    color-mix(in srgb, var(--shade-color) 70%, transparent),
                    color-mix(in srgb, var(--shade-color) 14%, transparent) 40px,
                    RGB(from var(--shade-color) r g b / 0) 56px),
    linear-gradient(to right,
                    color-mix(in srgb, var(--shade-color) 40%, transparent),
                    color-mix(in srgb, var(--shade-color) 14%, transparent) 7px,
                    RGB(from var(--shade-color) r g b / 0) 24px);
}
.sg-shadow:dir(rtl) {
  background-image:
    linear-gradient(to left,
                    color-mix(in srgb, var(--shade-color) 70%, transparent),
                    color-mix(in srgb, var(--shade-color) 14%, transparent) 40px,
                    RGB(from var(--shade-color) r g b / 0) 56px),
    linear-gradient(to left,
                    color-mix(in srgb, var(--shade-color) 40%, transparent),
                    color-mix(in srgb, var(--shade-color) 14%, transparent) 7px,
                    RGB(from var(--shade-color) r g b / 0) 24px);
}

@media (prefers-contrast: more) {
  .sg-border {
    min-width: 1px;
    background: color-mix(in srgb, currentColor var(--border-opacity), transparent);
  }
}
'''

SIDEBAR = '<object class="GtkLabel"><property name="label">Berths</property></object>'
CONTENT = ('<object class="GtkLabel"><property name="label">Harbour</property>'
           '<property name="hexpand">true</property><property name="vexpand">true</property></object>')


def split_view(collapsed, show):
    out = '  <object class="AdwOverlaySplitView" id="root">\n'
    out += f'    <property name="collapsed">{collapsed}</property>\n'
    out += f'    <property name="show-sidebar">{show}</property>\n'
    out += f'    <property name="sidebar">{SIDEBAR}</property>\n'
    out += f'    <property name="content">{CONTENT}</property>\n'
    out += '  </object>\n'
    return out


def half_open():
    def layer(cls, halign):
        return ('    <child type="overlay"><object class="GtkBox">'
                f'<property name="halign">{halign}</property><property name="can-target">false</property>'
                f'<style><class name="{cls}"/></style></object></child>\n')

    out = '  <object class="GtkOverlay" id="root">\n'
    out += '    <property name="overflow">hidden</property>\n'
    out += f'    <property name="child">{CONTENT}</property>\n'
    # `background` is the pane's class up to libadwaita 1.9, `overlay-pane` from 1.10; both paint
    # the window colours, and the one a version does not know has no rule there.
    out += ('    <child type="overlay"><object class="AdwBin"><property name="halign">start</property>'
            '<style><class name="sg-pane"/><class name="background"/><class name="overlay-pane"/></style>\n')
    out += f'      <property name="child">{SIDEBAR}</property>\n'
    out += '    </object></child>\n'
    out += layer('sg-dimming', 'fill')
    out += layer('sg-shadow', 'start')
    out += layer('sg-border', 'start')
    out += '  </object>\n'
    return out


STATES = [
    ('closed', 'collapsed, the sidebar hidden: the content alone', split_view('true', 'false'), STOCK_CSS),
    ('half-open', 'collapsed, the open fraction 0.5: the pane half out, dimming at 0.5, the edge shadow',
     half_open(), HALF_CSS),
    ('open', 'collapsed, the sidebar shown over the dimmed content', split_view('true', 'true'), STOCK_CSS),
    ('docked', 'not collapsed, the sidebar shown beside the content', split_view('false', 'true'), STOCK_CSS),
]

for state, what, body, css in STATES:
    with open(os.path.join(HERE, f'{state}.ref.ui'), 'w', encoding='utf-8') as f:
        f.write(HEAD.format(state=state, what=what) + body + '</interface>\n')
    with open(os.path.join(HERE, f'{state}.ref.css'), 'w', encoding='utf-8') as f:
        f.write(css)
