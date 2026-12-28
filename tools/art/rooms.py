#!/usr/bin/env python3
"""Sheets of the painted rooms, to look at: tools/art/rooms.py LEVEL OUT.png [ROOM ...]"""
import os
import sys

import numpy as np
from PIL import Image

import look
from paint import ROOT, CLEAR, memory, scenery


def room(level, m, n, art):
    buf = np.zeros((136, 224), int)
    g = look.LEVELS[level]['ground'][n]
    buf[:] = look.ramp(level, g[0]) + g[1]
    for pic, mirror, col, row, hid in scenery.room(level, m, n):
        if hid:
            continue
        a = art[pic][:, ::-1] if mirror else art[pic]
        y, x = row * 8 - 64, col * 8
        y0, y1, x1 = max(0, y), min(136, y + a.shape[0]), min(224, x + a.shape[1])
        if y1 > y0 and x1 > x:
            part = a[y0 - y:y1 - y, :x1 - x]
            view = buf[y0:y1, x:x1]
            swap = look.LEVELS[level]['swap'].get((n, pic))
            if swap:
                a_ = look.ramp(level, swap[0])
                old = (part >= a_) & (part < a_ + 8)
                part = np.where(old, part - a_ + look.ramp(level, swap[1]) if swap[1] else look.SHADOW, part)
            dark = part == look.SHADOW
            view[dark] -= np.minimum(view[dark] & 7, 2)
            solid = (part != CLEAR) & ~dark
            view[solid] = part[solid]
    return buf[:, 32:]


def main():
    level = int(sys.argv[1])
    m = memory.load(level)
    art = [np.array(Image.open(os.path.join(ROOT, 'art', 'scene%d' % level, '%02d.png' % n))) for n in range(scenery.COUNTS[level - 1])]
    rooms = [int(v) for v in sys.argv[3:]] or range(16 if level == 1 else 15)
    wide = 4 if len(rooms) > 4 else 2
    out = Image.new('P', (wide * 392, (len(rooms) + wide - 1) // wide * 280))
    out.putpalette(look.palette(level))
    for i, n in enumerate(rooms):
        im = Image.fromarray(room(level, m, n, art).astype(np.uint8), 'P').resize((384, 272), 0)
        out.paste(im, (i % wide * 392, i // wide * 280))
    out.convert('RGB').save(sys.argv[2])


if __name__ == '__main__':
    main()
