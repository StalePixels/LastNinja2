#!/usr/bin/env python3
"""Paints the loading screen, which is also the title and the panel: art/loading/screen.png.

The panel has common colours only, so it stays when a level brings its own.
"""
import os

import numpy as np

import look
from paint import ROOT, near, save
from figures import side
import memory

# ink or paper 0 to 7: dark, middle, light
TONES = [(0, 0, 0), (80, 81, 82), (12, 13, 14), (88, 90, 91), (8, 9, 10), (68, 69, 70), (65, 66, 67), (5, 6, 7)]


def main():
    d = memory.tape()[memory.SCREEN:memory.SCREEN + 6912]
    out = np.zeros((192, 256), int)
    on, kind = np.zeros((192, 256), bool), np.zeros((192, 256), int)
    for y in range(192):
        for x in range(256):
            bit = d[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1
            a = d[6144 + (y >> 3) * 32 + (x >> 3)]
            c = a & 7 if bit else a >> 3 & 7
            on[y, x], kind[y, x] = c != 0, c
    lit = side(on, -1, 0) | side(on, 0, -1)
    low = side(on, 1, 0) | side(on, 0, 1)
    y, x = np.mgrid[0:192, 0:256]
    for c in range(1, 8):
        k = on & (kind == c)
        t = TONES[c]
        out[k] = t[1]
        out[k & low] = t[0]
        out[k & lit] = t[2]
    name = on & (kind == 2) & (y < 72) & (x < 190)          # the big letters: red, lighter at the top
    out[name] = np.array([15, 14, 14, 13, 13, 12])[np.clip((y - 14) // 9, 0, 5)][name]
    two = on & (kind == 7) & (y > 40) & (y < 104) & (x < 190)
    out[two] = np.array([7, 6, 5, 6, 7])[np.clip((y - 44) // 12, 0, 4)][two]
    face = on & (kind == 7) & (y >= 120) & (x > 184)        # moonlight
    out[face] = np.where(near(on) >= 3, 75, 74)[face]
    town = on & (kind == 7) & (y >= 78) & (y < 126) & (x >= 200)
    out[town] = np.where((x * 3 + y * 5) % 11 < 2, 67, np.where(x % 24 < 12, 74, 73))[town]
    spiral = (y >= 144) & (y < 184) & (x >= 8) & (x < 88)   # flat: the program lights the cells
    for c, v in ((6, 66), (2, 14)):
        out[spiral & on & (kind == c)] = v
    save(os.path.join(ROOT, 'art', 'loading', 'screen.png'), out, look.palette(1))


if __name__ == '__main__':
    main()
