#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ui.py -- writes X.ui and X.css for every state of gen-ref.py: the widget side of the pair.
#
#   tests/reftests/media-viewer/gen-ui.py
#
# The viewer is the overlay child of a GtkOverlay that holds the gallery, as in the app. The test
# (media-viewer-reftest.c) binds the model, which makes one 360x240 item per entry, and puts the
# viewer into the state of the file's name through the private seam. The item and the tile are the
# stock widgets of the reference, so the same pixels land in both.
import os

HERE = os.path.dirname(os.path.abspath(__file__))

STATES = {
    'rest': 'the item at rest, the chrome visible',
    'chrome-hidden': 'as rest, nothing over the picture',
    'captioned': 'as rest, with a caption',
    'paging': '120 px towards the next item',
    'paging-at-end': '120 px of travel past the first item',
    'dragging-away': '144 px down, scaled 0.9, the backdrop at 0.5',
    'zoomed': 'zoom 2.5, centred',
    'zoomed-panned': 'zoom 2.5, panned to its start-side limit',
    'zoom-band-min': "zoom 0.8, the band's lower cap",
    'zoom-band-max': "zoom 5, the band's upper cap",
    'hero': 'half-way out of the first tile',
}
GALLERY = ('dragging-away', 'hero')

HEAD = '''<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->
<!-- SPDX-License-Identifier: MIT -->
<!-- %s: %s -->
<!-- Written by gen-ui.py. Edit that, not this. -->
<interface>
  <object class="GtkOverlay" id="root">
    <child>
      <object class="GtkBox"/>
    </child>
'''

TILE = '''          <child>
            <object class="GtkBox">
              <style><class name="tile"/></style>
            </object>
          </child>
'''

VIEWER = '''    <child type="overlay">
      <object class="PrielMediaViewer" id="viewer"/>
    </child>
  </object>
</interface>
'''

CSS = '''/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The item and the tile of the app, as gen-ref.py has them. Written by gen-ui.py. */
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

.gallery { margin: 100px 12px 0 12px; }
'''


def gallery():
    rows = []
    for _ in range(6):
        rows += ['        <child>', '          <object class="GtkBox">',
                 '            <property name="spacing">6</property>',
                 '            <property name="homogeneous">true</property>']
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


for name, comment in STATES.items():
    out = HEAD % (name, comment)
    if name in GALLERY:
        out += gallery()
    out += VIEWER
    with open(os.path.join(HERE, name + '.ui'), 'w') as f:
        f.write(out)
    with open(os.path.join(HERE, name + '.css'), 'w') as f:
        f.write(CSS)
