#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ref.py -- writes X.ref.ui and X.ref.css for every row of the state table in
# docs/design/media-viewer.md, from stock widgets only.
#
#   tests/reftests/media-viewer/gen-ref.py
#
# Every number is the one in that table, for a 360x740 viewer holding a 3:2 landscape item, so the
# fit rect is 360x240 at (0, 250). A reference cannot transform a widget, so each piece is placed
# by its CSS margins and sized by min-width and min-height, and the pieces are the overlay children
# of a GtkOverlay, which do not contribute to its measurement: a 1800 px picture inflates nothing.
# A piece mirrors in RTL because it is halign start with margin-left in LTR and margin-right in
# RTL, which is the mirror of the same x.
import os

HERE = os.path.dirname(os.path.abspath(__file__))

COUNTER = '3 of 24'
CAPTION = 'Dune path, 14 July 2026'

# name: (comment, [(x, y, w, h) of each item, in the viewer's coordinates], reveal, the chrome's
#        opacity, caption, gallery, the clip's rect or None)
STATES = {
    'rest': ('the item at rest, the chrome visible',
             [(0, 250, 360, 240)], 1.0, 1.0, False, False, None),
    'chrome-hidden': ('as rest, nothing over the picture',
                      [(0, 250, 360, 240)], 1.0, 0.0, False, False, None),
    'captioned': ('as rest, with a caption',
                  [(0, 250, 360, 240)], 1.0, 1.0, True, False, None),
    'paging': ('120 px towards the next item, 12 px of backdrop between them',
               [(-120, 250, 360, 240), (252, 250, 360, 240)], 1.0, 0.0, False, False, None),
    'paging-at-end': ('120 px of travel past the first item, 56 px through the band',
                      [(56, 250, 360, 240)], 1.0, 0.0, False, False, None),
    'dragging-away': ('144 px down, scaled 0.9, the backdrop at 0.5 over the dimming',
                      [(18, 406, 324, 216)], 0.5, 0.0, False, True, None),
    'zoomed': ('zoom 2.5, centred: the viewer is full of the picture',
               [(-270, 70, 900, 600)], 1.0, 0.0, False, False, None),
    'zoomed-panned': ('zoom 2.5, panned to its start-side limit',
                      [(0, 70, 900, 600)], 1.0, 0.0, False, False, None),
    'zoom-band-min': ("zoom 0.8, the band's lower cap: backdrop all around the picture",
                      [(36, 274, 288, 192)], 1.0, 0.0, False, False, None),
    'zoom-band-max': ("zoom 5, the band's upper cap: clipped by the screen",
                      [(-720, -230, 1800, 1200)], 1.0, 0.0, False, False, None),
    'hero': ('half-way out of the first tile, the backdrop at 0.5 over the dimming',
             [(-8, 175, 261, 174)], 0.5, 0.0, False, True, (6, 50, 234, 424)),
}

HEAD = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
<!-- %s: %s -->
<!-- Written by gen-ref.py. Edit that, not this. -->
<interface>
  <object class="GtkOverlay" id="root">
    <child>
      <object class="GtkBox"/>
    </child>
'''

FILL = '''    <child type="overlay">
      <object class="GtkBox">
        <style><class name="%s"/></style>
      </object>
    </child>
'''

PICTURE = '''%s<child type="overlay">
%s  <object class="GtkBox">
%s    <property name="halign">start</property>
%s    <property name="valign">start</property>
%s    <style><class name="picture"/><class name="p%d"/></style>
%s  </object>
%s</child>
'''

CLIP = '''    <child type="overlay">
      <object class="GtkOverlay">
        <property name="halign">start</property>
        <property name="valign">start</property>
        <property name="overflow">hidden</property>
        <style><class name="clip"/></style>
        <child>
          <object class="GtkBox"/>
        </child>
%s      </object>
    </child>
'''

TILE = '''          <child>
            <object class="GtkBox">
              <style><class name="tile"/></style>
            </object>
          </child>
'''

CHROME = '''    <child type="overlay">
      <object class="GtkOverlay">
        <style><class name="chrome"/></style>
        <child>
          <object class="GtkBox"/>
        </child>
        <child type="overlay">
          <object class="GtkButton">
            <property name="icon-name">go-previous-symbolic</property>
            <property name="halign">start</property>
            <property name="valign">start</property>
            <property name="margin-start">12</property>
            <property name="margin-top">12</property>
            <style><class name="osd"/><class name="circular"/></style>
          </object>
        </child>
        <child type="overlay">
          <object class="GtkLabel">
            <property name="label">%s</property>
            <property name="halign">center</property>
            <property name="valign">start</property>
            <property name="margin-top">16</property>
            <style><class name="osd"/><class name="counter"/></style>
          </object>
        </child>
        <child type="overlay">
          <object class="GtkBox">
            <property name="spacing">6</property>
            <property name="halign">end</property>
            <property name="valign">start</property>
            <property name="margin-end">12</property>
            <property name="margin-top">12</property>
            <child>
              <object class="GtkButton">
                <property name="icon-name">zoom-out-symbolic</property>
                <property name="sensitive">false</property>
                <style><class name="osd"/><class name="circular"/></style>
              </object>
            </child>
            <child>
              <object class="GtkButton">
                <property name="icon-name">zoom-in-symbolic</property>
                <style><class name="osd"/><class name="circular"/></style>
              </object>
            </child>
          </object>
        </child>
%s      </object>
    </child>
''' % (COUNTER, '%s')

CAPTION_PIECE = '''        <child type="overlay">
          <object class="GtkLabel">
            <property name="label">%s</property>
            <property name="halign">center</property>
            <property name="valign">end</property>
            <property name="margin-bottom">12</property>
            <style><class name="osd"/><class name="caption"/></style>
          </object>
        </child>
''' % CAPTION

CSS_HEAD = '''/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* docs/design/media-viewer.md, "States" and "CSS nodes and stylesheet". Written by gen-ref.py.
 * Here .picture stands in for the app's item, .tile for a thumbnail of the gallery behind the
 * viewer, and .clip for the clip the widget applies in its own snapshot. */
'''

CSS_COMMON = '''
.dimming { background: var(--shade-color); }
.backdrop { background: var(--window-bg-color); }

.counter,
.caption {
  padding: 4px 12px;
  border-radius: 9999px;
}

@media (prefers-contrast: more) {
  .counter,
  .caption { box-shadow: 0 0 0 1px currentColor; }
}

/* The item is a photograph, so it is the same pixels in every variant. The period is in pixels,
 * so two zoom levels are a different number of stripes and not one gradient stretched. */
.picture {
  background-image: repeating-linear-gradient(135deg,
    rgb(46 92 138) 0px, rgb(46 92 138) 20px, rgb(188 214 239) 20px, rgb(188 214 239) 40px);
}

.tile {
  min-width: 108px;
  min-height: 108px;
  background-image: repeating-linear-gradient(45deg,
    rgb(120 102 76) 0px, rgb(120 102 76) 8px, rgb(214 198 160) 8px, rgb(214 198 160) 16px);
}

/* Three columns of 108 px tiles, 12 px side margins, 6 px gaps, the first row at y 100. */
.gallery { margin: 100px 12px 0 12px; }
'''


def fmt(value):
    return ('%g' % value)


def place(selector, rect):
    x, y, width, height = rect
    out = '%s { min-width: %dpx; min-height: %dpx; margin-top: %dpx; }\n' % (
        selector, width, height, y)
    out += '%s:dir(ltr) { margin-left: %dpx; }\n' % (selector, x)
    out += '%s:dir(rtl) { margin-right: %dpx; }\n' % (selector, x)
    return out


def gallery():
    rows = []
    for _ in range(6):
        rows += [
            '        <child>',
            '          <object class="GtkBox">',
            '            <property name="spacing">6</property>',
            '            <property name="homogeneous">true</property>',
        ]
        rows += (TILE * 3).rstrip('\n').split('\n')
        rows += ['          </object>', '        </child>']
    return ('    <child type="overlay">\n'
            '      <object class="GtkBox">\n'
            '        <property name="orientation">vertical</property>\n'
            '        <property name="valign">start</property>\n'
            '        <property name="spacing">6</property>\n'
            '        <style><class name="gallery"/></style>\n'
            + '\n'.join(rows) + '\n'
            '      </object>\n'
            '    </child>\n')


def picture(index, pad):
    return PICTURE % (pad, pad, pad, pad, pad, index, pad, pad)


def ui(name):
    comment, pictures, _, _, caption, gal, clip = STATES[name]
    out = HEAD % (name, comment)
    if gal:
        out += gallery()
    out += FILL % 'dimming'
    out += FILL % 'backdrop'
    if clip:
        out += CLIP % ''.join(picture(i, '        ') for i in range(len(pictures)))
    else:
        out += ''.join(picture(i, '    ') for i in range(len(pictures)))
    out += CHROME % (CAPTION_PIECE if caption else '')
    return out + '  </object>\n</interface>\n'


def css(name):
    comment, pictures, reveal, chrome, _, _, clip = STATES[name]
    out = CSS_HEAD + CSS_COMMON
    out += '\n/* %s */\n' % comment
    out += '.backdrop { opacity: %s; }\n' % fmt(reveal)
    out += '.chrome { opacity: %s; }\n' % fmt(chrome)
    if clip:
        out += place('.clip', clip)
    for index, rect in enumerate(pictures):
        x, y, width, height = rect
        if clip:
            x, y = x - clip[0], y - clip[1]
        out += place('.p%d' % index, (x, y, width, height))
    return out


for state in STATES:
    with open(os.path.join(HERE, state + '.ref.ui'), 'w') as f:
        f.write(ui(state))
    with open(os.path.join(HERE, state + '.ref.css'), 'w') as f:
        f.write(css(state))
