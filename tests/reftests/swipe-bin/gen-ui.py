#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-ui.py -- writes X.ui (the PrielSwipeBin side of a reftest) from X.ref.ui (stock widgets).
#
#   tests/reftests/swipe-bin/gen-ui.py
#
# Every row of the reference that carries an action strip becomes a PrielSwipeBin whose id tells
# the driver (tests/swipe-bin-reftest.c) the state to hold: `<side>:<offset>[:exited][:collapse=F]`.
# The child of the bin is the reference's content box without the `content` and `shifted` classes:
# the widget supplies the `content` node itself.
import copy
import os
import sys
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.abspath(__file__))
ROLES = ('destructive', 'success', 'warning')


def classes(obj):
    style = obj.find('style')
    return [c.get('name') for c in style] if style is not None else []


def obj_prop(obj, name):
    for p in obj.findall('property'):
        if p.get('name') == name:
            return p
    return None


def find_action(bin_obj):
    for ch in bin_obj.findall('child'):
        if ch.get('type') == 'overlay':
            return ch.find('object')
    return None


def content_of(bin_obj):
    prop = obj_prop(bin_obj, 'child')
    inner = prop.find('object')
    return inner


def strip_classes(box):
    style = box.find('style')
    if style is None:
        return
    for c in list(style):
        if c.get('name') in ('content', 'shifted'):
            style.remove(c)
    if len(style) == 0:
        box.remove(style)


def swipe_action(action_obj):
    cl = classes(action_obj)
    side = 'start' if 'start' in cl else 'end'
    role = next((r for r in ROLES if r in cl), 'accent')
    image = None
    for ch in action_obj.findall('child'):
        if ch.get('type') == 'overlay':
            image = ch.find('object')
    icon = obj_prop(image, 'icon-name').text
    act = ET.Element('object', {'class': 'PrielSwipeAction'})
    for n, v in (('title', 'Action'), ('icon-name', icon), ('action-name', 'test.' + side), ('role', role)):
        p = ET.SubElement(act, 'property', {'name': n})
        p.text = v
    return side, act


def convert(name, donor):
    tree = ET.parse(os.path.join(HERE, name + '.ref.ui'))
    comment_line = open(os.path.join(HERE, name + '.ref.ui'), encoding='utf-8').read().split('\n')[3]
    index = 0
    for row in tree.iter('object'):
        if row.get('class') != 'GtkListBoxRow':
            continue
        index += 1
        child_prop = obj_prop(row, 'child')
        bin_obj = child_prop.find('object')
        action = find_action(bin_obj)
        collapsing = bin_obj.get('class') == 'AdwBin'
        if collapsing:
            action = obj_prop(bin_obj, 'child').find('object')
            content = copy.deepcopy(donor)
        else:
            content = copy.deepcopy(content_of(bin_obj))
        strip_classes(content)

        swipe = ET.Element('object', {'class': 'PrielSwipeBin'})
        if action is not None:
            side, act = swipe_action(action)
            width = int(obj_prop(action, 'width-request').text) if not collapsing else 0
            bid = '%s:%d' % (side, width)
            if collapsing:
                bid = '%s:0:exited:collapse=0.6' % side
            elif 'armed' in classes(bin_obj) and width >= 300:
                bid += ':exited'
            swipe.set('id', '%s#%d' % (bid, index))
            pa = ET.SubElement(swipe, 'property', {'name': side + '-action'})
            pa.append(act)
        pc = ET.SubElement(swipe, 'property', {'name': 'child'})
        pc.append(content)

        child_prop.remove(bin_obj)
        child_prop.append(swipe)

    ET.indent(tree, space='  ')
    body = ET.tostring(tree.getroot(), encoding='unicode')
    out = ('<?xml version="1.0" encoding="UTF-8"?>\n'
           '<!-- SPDX-FileCopyrightText: 2026 Pascal Garber -->\n'
           '<!-- SPDX-License-' 'Identifier: MIT -->\n'
           + comment_line + '\n' + body + '\n')
    with open(os.path.join(HERE, name + '.ui'), 'w', encoding='utf-8') as f:
        f.write(out)


def main():
    donor_tree = ET.parse(os.path.join(HERE, 'armed-end.ref.ui'))
    rows = [o for o in donor_tree.iter('object') if o.get('class') == 'GtkListBoxRow']
    donor = content_of(obj_prop(rows[1], 'child').find('object'))
    names = sorted(f[:-7] for f in os.listdir(HERE) if f.endswith('.ref.ui'))
    for n in names:
        convert(n, donor)
    print('wrote %d files' % len(names))


if __name__ == '__main__':
    sys.exit(main())
