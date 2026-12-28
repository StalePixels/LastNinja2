#!/usr/bin/env python3
"""Paints the scenery: every PNG of art/scene1 to art/scene6, from the original's pictures.

    tools/art/paint.py [LEVEL ...]

The original has dots for its greys. This takes them away: the share of black round a
pixel is its shade, and lines, edges and lights stay sharp. What a picture is made of
comes from look.py: one ramp of 8 shades for a picture, or for a part of it.
"""
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import look  # noqa: E402
import memory  # noqa: E402
import scenery  # noqa: E402

CLEAR = 227


def blur(a, r):
    """The sum of a in a box of 2r+1."""
    p = np.pad(a, r)
    c = np.pad(p.cumsum(0).cumsum(1), ((1, 0), (1, 0)))
    n = 2 * r + 1
    return c[n:, n:] - c[:-n, n:] - c[n:, :-n] + c[:-n, :-n]


def near(a):
    """How many of the 4 neighbours are set."""
    p = np.pad(a.astype(int), 1)
    return p[:-2, 1:-1] + p[2:, 1:-1] + p[1:-1, :-2] + p[1:-1, 2:]


def close(a, r):
    """Fills holes and gaps up to 2r wide."""
    p = np.pad(a, 2 * r)
    d = blur(p.astype(int), r) > 0
    return ~(blur((~d).astype(int), r) > 0)[2 * r:-2 * r or None, 2 * r:-2 * r or None]


def shades(px, fill=0, flat=False):
    """(opaque, shade 0 to 7) of a decoded picture."""
    px = np.array(px)
    black = px == 2
    opaque = px != 0
    if fill:
        opaque = opaque | close(black, fill)
    n = blur(opaque.astype(int), 2)
    dark = blur((black & opaque).astype(int), 2) / np.maximum(n, 1)
    level = np.interp(dark, [0, .12, .3, .5, .72, 1], [6, 5.4, 4.6, 3.6, 2.4, 1.4])
    s = np.rint(level).astype(int)
    line = black & (near(black) >= 1) & (dark < .72)
    s[line] = 0 if not flat else 1
    white = opaque & ~black
    light = white & (near(white) >= 1) & (dark > .45)
    s[light] = np.maximum(s[light], 6)
    s[white & (near(white) >= 2) & (dark < .3)] = 6
    return opaque, np.clip(s, 0, 7), black


def picture(level, m, n):
    """The painted picture: an array of palette indexes."""
    spec = look.LEVELS[level]['pictures'].get(n, ('stone', {}))
    if isinstance(spec, str):
        spec = (spec, {})
    name, opt = spec
    px = scenery.picture(level, m, n)
    how = scenery.picture_place(level, m, n)[3]
    fill = opt.get('fill', 0 if name == 'line' else 1 if how == 'or' else 0)
    opaque, s, black = shades(px, fill)
    out = np.full(s.shape, CLEAR)
    y, x = np.mgrid[0:s.shape[0], 0:s.shape[1]]
    if name == 'line':                          # thin things: one colour
        out[opaque] = look.ramp(level, opt['of']) + opt.get('shade', 1)
        return out
    if name == 'shadow':                        # darkens what is under it
        out[opaque] = look.SHADOW
        return out
    if name in ('water', 'sludge'):             # waves
        s[(s < 3) & ((x + 5 * (y // 5 % 4)) % 16 < 6) & (y % 5 == 0)] += 2
        s = np.minimum(s + 1, 7)
    base = look.ramp(level, name)
    add = opt.get('add', 0)
    out[opaque] = base + np.clip(s[opaque] + add, 0, 7)
    for test, other, plus in opt.get('parts', []):
        k = opaque & np.asarray(eval(test, {'x': x, 'y': y, 's': s, 'black': black, 'np': np, 'near': near, 'solid': near(black) == 4}), bool)
        out[k] = look.ramp(level, other) + np.clip(s[k] + plus, 0, 7)
    return out


def save(path, a, palette):
    im = Image.fromarray(a.astype(np.uint8), 'P')
    im.putpalette(palette)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def main():
    for level in [int(v) for v in sys.argv[1:]] or range(1, 7):
        m = memory.load(level)
        pal = look.palette(level)
        for n in range(scenery.COUNTS[level - 1]):
            save(os.path.join(ROOT, 'art', 'scene%d' % level, '%02d.png' % n), picture(level, m, n), pal)


if __name__ == '__main__':
    main()
