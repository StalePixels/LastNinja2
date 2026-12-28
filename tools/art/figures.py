#!/usr/bin/env python3
"""Paints the people, weapons, creatures and the things of the panel: art/body, art/blade,
art/coatN, art/creatureN and art/iconN.

A body has the ninja's colours, 16 to 31. The sprite of a guard adds 16 or 32 to them. So
all figures have cloth, skin and light at the same places of their 16.
"""
import json
import os
import sys

import numpy as np

import look
from paint import CLEAR, ROOT, near, save

sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import creatures  # noqa: E402
import items  # noqa: E402
import memory  # noqa: E402

CLOTH, SKIN, LIGHT, CAP = 16, 21, 25, 29


def decode(m, a, w, h, masked, order):
    """0 clear, 1 light, 2 dark. order: the pixels are the first byte of a pair."""
    out = np.zeros((h, w * 8), int)
    for y in range(h):
        for x in range(w):
            p = a + (y * w + x) * (2 if masked else 1)
            bits, clear = (m[p], m[p + 1]) if masked and order else (m[p + 1], ~m[p] & 255) if masked else (m[p], 0)
            for b in range(8):
                k = 128 >> b
                out[y, x * 8 + b] = 2 if bits & k else 1 if clear & k else 0
    return out


def groups(a):
    """The size of the 8-connected group of each set pixel."""
    out, seen = np.zeros(a.shape, int), np.zeros(a.shape, bool)
    for y0, x0 in zip(*np.nonzero(a)):
        if seen[y0, x0]:
            continue
        todo, got = [(y0, x0)], []
        seen[y0, x0] = True
        while todo:
            y, x = todo.pop()
            got.append((y, x))
            for j in range(max(0, y - 1), min(a.shape[0], y + 2)):
                for i in range(max(0, x - 1), min(a.shape[1], x + 2)):
                    if a[j, i] and not seen[j, i]:
                        seen[j, i] = True
                        todo.append((j, i))
        for y, x in got:
            out[y, x] = len(got)
    return out


def side(solid, dx, dy):
    """Pixels with nothing beside them on that side."""
    p = np.pad(solid, 1)
    h, w = solid.shape
    return solid & ~p[1 + dy:1 + dy + h, 1 + dx:1 + dx + w]


def cloth(px):
    """How much light falls on each dark pixel, 0 to 4: from the left and from above."""
    solid = px > 0
    s = np.ones(px.shape, int)
    s[side(solid, -1, 0)] = 3
    s[np.roll(side(solid, -1, 0), 1, 1) & solid] = 2
    s[side(solid, 0, -1)] = 3
    s[side(solid, 1, 0)] = 0
    s[side(solid, 0, 1)] = 0
    s[near(px == 1) > 0] = np.maximum(s[near(px == 1) > 0], 1)
    return s


def body(px):
    out = np.full(px.shape, CLEAR)
    dark, light = px == 2, px == 1
    out[dark] = CLOTH + cloth(px)[dark]
    g = groups(light)
    out[light] = CLOTH + 4                      # a fold of the cloth
    out[light & (g >= 3)] = SKIN + 2
    out[light & (g >= 6)] = SKIN + 3
    return out


def coat(px):
    out = np.full(px.shape, CLEAR)
    dark, light = px == 2, px == 1
    s = cloth(px)
    out[dark] = CAP + np.minimum(s, 2)[dark]
    out[light] = SKIN + 2
    out[light & (near(dark) >= 2)] = SKIN + 1
    out[light & side(px > 0, -1, 0)] = SKIN + 3
    return out


def ramp4(level, name):
    """Four shades from dark to light."""
    if isinstance(name, int):
        return [name + i for i in range(4)] if name else [0, 1, 2, 3]
    r = look.ramp(level, name)
    return [r + 1, r + 3, r + 5, r + 7]


def creature(level, name, px):
    dark_name, light_name, up = look.CREATURES[name]
    names = look.LEVELS[level]['ramps']
    pick = lambda n, other: n if isinstance(n, int) or n in names else other
    d, l = ramp4(level, pick(dark_name, 72)), ramp4(level, pick(light_name, 72))
    out = np.full(px.shape, CLEAR)
    dark, light = px == 2, px == 1
    s = np.array([0, 0, 1, 2, 2])[cloth(px)] + (up if (px == 1).sum() < 8 else 0)
    if name == 'gas':                           # blue, and yellow at the top
        y = np.mgrid[0:px.shape[0], 0:px.shape[1]][0]
        out[px > 0] = np.where(y < 4, 67, np.where(y < 6, 66, 71))[px > 0]
        return out
    if name in ('fire', 'flame'):               # hot in the middle
        y, x = np.mgrid[0:px.shape[0], 0:px.shape[1]]
        out[px > 0] = np.array(d)[(x * 7 + y * 5) % 4][px > 0]
        return out
    out[dark] = np.array(d)[np.minimum(s, 3)][dark]
    out[light] = np.array(l)[2 + (near(light) >= 3)][light]
    if name == 'juggler':
        y, x = np.mgrid[0:px.shape[0], 0:px.shape[1]]
        head = (y < 9) & light & (px.shape[0] == 20)
        out[head] = SKIN + 2
    return out


# The colour of a thing from the attribute that the original gives it: ink 0 to 7.
INK = [(1, 3), (80, 82), (12, 15), (13, 15), (84, 87), (69, 71), (65, 67), (74, 75)]


def icon(m, a, w, h, px):
    out = np.zeros(px.shape, int)
    n = w * h
    for y in range(h):
        for x in range(w * 8):
            v = m[a + n + (y >> 3) * w + (x >> 3)]
            if px[y, x]:
                lo, hi = INK[v & 7]
                out[y, x] = hi if side(px > 0, -1, 0)[y, x] or side(px > 0, 0, -1)[y, x] else (lo + hi + 1) // 2
    return out


def main():
    pal = [look.palette(l) for l in range(7)]
    blocks = {l: memory.load(l) for l in range(1, 7)}
    pieces, shared, _, _ = items.persons()
    region = bytearray()
    for l, a, n in pieces:
        region += blocks[l][a:a + n]
    for i, a, w, h, masked in shared:
        px = decode(region, a, w, h, masked, True)
        if i.startswith('blade'):
            n = int(i[-2:])
            out = np.where(px > 0, 75 if n < 7 else 91 if n < 11 else 90, CLEAR)
        elif i.startswith('coat'):
            out = coat(px)
        elif i in ('icon/found', 'icon/held'):
            out = np.where(px > 0, 7, 0)
        elif i.startswith('icon'):
            out = icon(region, a, w, h, px)
        else:
            out = body(px)
        save(os.path.join(ROOT, 'art', i + '.png'), out, pal[0])
    for level, m in blocks.items():
        names = {at: n.rstrip('0123456789') for n, at, _, _ in creatures.parts(level)[1]}
        for i, a, w, h, masked in items.pictures(level):
            kind, rest = i.split('/')
            if kind.startswith('scene'):
                continue
            other = int(rest, 16) not in names  # these are in the form of the scenery
            px = decode(m, a, w, h, masked, not other)
            name = 'fan' if other and level == 5 else 'burner' if rest == 'a0d4' else 'gas' if other else names[int(rest, 16)].replace('boatback', 'boat')
            save(os.path.join(ROOT, 'art', i + '.png'), creature(level, name, px), pal[level])


if __name__ == '__main__':
    main()
