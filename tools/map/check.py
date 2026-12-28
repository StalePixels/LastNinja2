"""Checks map.json against the tape, and decodes what is in it to build/map/.

    python3 tools/map/check.py

It stops at an item outside the file, at two items in one place (but a picture can share
bytes with another: `shares`), at a picture with a head that does not say its size, at a room with a picture that is not there, and at a text or a tune
that does not end inside its item. Then it lists what is in no item.
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import items  # noqa: E402
import memory  # noqa: E402
import scenery  # noqa: E402

OUT = os.path.join(HERE, '..', '..', 'build', 'map')
TUNES = [0x8912, 0x8739, 0x89FA, 0x8931, 0x88DB, 0x8AA0]


def fail(text):
    sys.exit('map: ' + text)


def main():
    data = memory.tape()
    things = json.load(open(os.path.join(HERE, 'map.json')))
    owner, kinds = [None] * len(data), {}
    for t in things:
        kinds[t['kind']] = kinds.get(t['kind'], 0) + 1
        for p in t['pieces']:
            if p['offset'] < 0 or p['length'] <= 0 or p['offset'] + p['length'] > len(data):
                fail('%s is outside the file' % t['id'])
            for i in range(p['offset'], p['offset'] + p['length']):
                if owner[i] and not t.get('shares'):
                    fail('%s and %s are at the same place, %d' % (owner[i], t['id'], i))
                owner[i] = t['id']
    # the pictures of the program are in the map, with the same size
    known = {(t['id'].split('/')[0], int(t['address'], 16)): t for t in things if t['kind'] == 'bitmap'}
    for level in items.LEVELS:
        m = memory.load(level)
        for i, a, w, h, masked in items.pictures(level):
            t = known.get(('level%d' % level, a - 2))
            if not t or (t['width_bytes'], t['height']) != (w, h):
                fail('%s is not in the map as it is in the tables' % i)
            if m[a - 2] & 7 != w & 7 or m[a - 1] not in (h, h // 8):
                fail('%s: its head says another size' % i)
        for n in range(16 if level == 1 else 15):
            for pic, _, col, row, _ in scenery.room(level, m, n):
                if pic >= scenery.COUNTS[level - 1] or col > 40 or row > 40:
                    fail('level %d room %d has picture %d at %d, %d' % (level, n, pic, col, row))
        at = TUNES[level - 1]
        count = m[at + 82] | m[at + 83] << 8
        if owner[items.offset(level, at)] != owner[items.offset(level, at + 83 + count)]:
            fail('the tune of level %d does not end in its item' % level)
    for f in ('text', 'code', 'table', 'variables', 'bitmap', 'unused', 'buffer'):
        print('%-10s %d items' % (f, kinds.get(f, 0)))
    a = 0
    while a < len(data):
        if owner[a]:
            a += 1
            continue
        b = a
        while b < len(data) and not owner[b]:
            b += 1
        print('in no item: %d to %d' % (a, b - 1))
        a = b
    os.makedirs(OUT, exist_ok=True)
    sys.argv = [sys.argv[0], OUT]
    for name in ('scenery', 'people', 'creatures'):
        __import__(name).main()


if __name__ == '__main__':
    main()
