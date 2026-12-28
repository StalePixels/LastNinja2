#!/usr/bin/env python3
"""Writes src/view/looks.c from look.py: the grounds, and the pictures that need more than
a plain blit."""
import os

import look
from paint import ROOT


def main():
    o = ['/* tools/art/tables.py writes this from tools/art/look.py. */', '#include "view.h"', '',
         '/* The colour of the ground in each room. */', 'const uint8_t grounds[6][16] = {']
    rows = []
    for l in range(1, 7):
        g = look.LEVELS[l]['ground']
        o.append('    { ' + ', '.join(str(look.ramp(l, g[r][0]) + g[r][1]) for r in range(16)) + ' },')
        for n, spec in sorted(look.LEVELS[l]['pictures'].items()):
            if spec == 'shadow':
                rows.append((l, 255, n, 1, 0))
        for (r, n), (a, b) in sorted(look.LEVELS[l]['swap'].items()):
            rows.append((l, r, n, look.ramp(l, a), look.ramp(l, b) if b else 1))
    o += ['};', '', '/* Level, room, picture, and the ramp that becomes another. To 1: a shadow. */', 'const look_t looks[] = {']
    o += ['    { %d, %d, %d, %d, %d },' % r for r in rows] + ['    { 0, 0, 0, 0, 0 }', '};', '']
    open(os.path.join(ROOT, 'src', 'view', 'looks.c'), 'w').write('\n'.join(o))


if __name__ == '__main__':
    main()
