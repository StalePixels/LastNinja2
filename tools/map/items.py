"""Every item of the original, for map.json and gfx/pictures.json.

    python3 tools/map/items.py          writes tools/map/map.json and gfx/pictures.json
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import creatures  # noqa: E402
import memory  # noqa: E402
import people  # noqa: E402
import scenery  # noqa: E402

ROOT = os.path.join(HERE, '..', '..')
LEVELS = range(1, 7)
ICONS = [0x6D6B, 0x6DBD, 0x6CDC, 0x6E9F, 0x6EB5, 0x6F4A]    # word tables: the things in the panel
FAN = 0x8047
# Pages: the block of a level, the people, and the finished pictures.
PAGE_LEVEL, PAGE_PEOPLE_SOURCE = 48, 82
PAGE_PEOPLE, PAGES_PEOPLE = 74, 8
PAGE_PICTURES, PAGES_PICTURES = 65, 7


def places():
    src = open(os.path.join(ROOT, 'src', 'rules', 'places.c')).read()
    names = re.findall(r'uint16_t (\w+);', open(os.path.join(ROOT, 'src', 'rules', 'rules.h')).read().split('places_t;')[0].split('typedef struct {')[1])
    rows = [[int(v, 16) for v in r.split(',')] for r in re.findall(r'\{ (0x[^}]*) \}', src)]
    return [dict(zip(names, r)) for r in rows]


def pictures(level):
    """[(id, address of the bytes, width in bytes, height, masked)] of one level"""
    m = memory.load(level)
    out = []
    for n in range(scenery.COUNTS[level - 1]):
        a, w, h, how = scenery.picture_place(level, m, n)
        out.append(('scene%d/%02d' % (level, n), a + 2, w, h, how == 'mask'))
    seen = {}
    for name, a, _, _ in creatures.parts(level)[1]:
        p = people.Part(m, a)
        if p.w and a not in seen:
            seen[a] = 1
            out.append(('creature%d/%04x' % (level, a), a + 2, p.w, p.rows, p.masked))
    if level == 5:
        for i in range(3):
            a = people.word(m, FAN + 2 * i)
            out.append(('creature5/%04x' % a, a + 2, m[a] & 63, m[a + 1] * 8, bool(m[a] & 128)))
    if level == 3:                              # a gas burner, and its flame
        for a in (0xA0D4, 0xA0F6, 0xA108, 0xA11A):
            out.append(('creature3/%04x' % a, a + 2, m[a] & 63, m[a + 1] * 8, bool(m[a] & 128)))
    return out


def coat_set(level, kind):
    """(first address, end, parts) of the coats of one kind of guard"""
    m = memory.load(level)
    seen = {}
    for pose in range(50):
        p, _, _ = people.coat(m, level, kind, pose)
        seen[p.at] = p
    first, last = min(seen), max(seen)
    return first, last + seen[last].size(), seen


def persons():
    """The pictures that all levels share: people, weapons, the coats of the guards and the
    things of the panel. Each different one is there once.

    Returns the pieces of the region as (level, address, length), the pictures with their
    offset in the region, and for the program the offset of each coat set and the picture
    of each thing."""
    m = memory.load(1)
    first, end = 0xA6C2, 0xC07E
    pieces, size = [(1, first, end - first)], end - first
    out, seen = [], {}
    for pose in range(people.POSES):
        for p in people.body(m, pose):
            seen[p.at] = p
    for n, a in enumerate(sorted(seen)):
        if seen[a].w:
            out.append(('body/%03d' % n, a + 2 - first, seen[a].w, seen[a].rows, seen[a].masked))
    for i in range(1, 18):
        p = people.weapon(m, i)
        out.append(('blade/%02d' % i, p.at + 2 - first, p.w, p.rows, p.masked))
    sets, known, coats = {}, {}, []
    for level in LEVELS:
        for kind in (1, 2):
            a, b, seen = coat_set(level, kind)
            data = bytes(memory.load(level)[a:b])
            if data not in sets:
                name = chr(97 + len(sets))
                sets[data] = size
                pieces.append((level, a, b - a))
                for i, p in enumerate(sorted(seen)):
                    if seen[p].w:
                        out.append(('coat/%s%02d' % (name, i), size + p + 2 - a, seen[p].w, seen[p].rows, seen[p].masked))
                size += b - a
            coats.append(sets[data])
    things = []
    for level in LEVELS:
        m = memory.load(level)
        for n in range(1, 18):
            if n < 16:
                a = people.word(m, ICONS[level - 1] + 2 * n)
                w, h = m[a] & 15, m[a + 1] * 8
                length = w * h + w * h // 8
                a += 2
            else:                               # two words over the thing: found, holding
                a, w, h, length = ICONS[level - 1] + (0x20 if n == 16 else 0x44), 6, 6, 36
            data = bytes(m[a:a + length])
            if n == 6:
                things.append(0)
                continue
            if data not in known:
                known[data] = size
                pieces.append((level, a, length))
                out.append(('icon/%s' % {16: 'found', 17: 'held'}.get(n, '%d%02d' % (level, n)), size, w, h, False))
                size += length
            things.append(known[data])
    return pieces, out, coats, things


def offset(level, address):
    return memory.PLACE[level - 1] + address - memory.FIRST


def tables():
    regions, groups, pics = [], [], []
    pieces, shared, _, _ = persons()
    regions.append({'name': 'people', 'page': PAGE_PEOPLE_SOURCE, 'first': '0x0000',
                    'pieces': [{'file': 1, 'offset': offset(l, a), 'length': n} for l, a, n in pieces]})
    groups.append({'name': 'people', 'region': 'people', 'page': PAGE_PEOPLE, 'pages': PAGES_PEOPLE, 'pictures': ['body', 'blade', 'coat', 'icon']})

    def add(region, sets, items):
        for i, a, w, h, masked in items:
            p = {'id': i, 'region': region, 'address': '0x%04X' % a, 'kind': 'bitmap', 'width_bytes': w, 'height': h}
            if masked:
                p['masked'] = True
            p['ink'] = 'black'
            p['sets'] = sets
            pics.append(p)
    add('people', ['common'], shared)
    for l in LEVELS:
        regions.append({'name': 'level%d' % l, 'page': PAGE_LEVEL, 'first': '0x%04X' % memory.FIRST,
                        'pieces': [{'file': 1, 'offset': memory.PLACE[l - 1], 'length': memory.LENGTH}]})
        groups.append({'name': 'level%d' % l, 'region': 'level%d' % l, 'page': PAGE_PICTURES, 'pages': PAGES_PICTURES,
                       'pictures': ['%s%d' % (n, l) for n in ('scene', 'creature')]})
        add('level%d' % l, ['common', 'level%d' % l], pictures(l))
    return {'regions': regions, 'groups': groups,
            'sets': [{'name': 'common', 'first': 0, 'count': 96}] + [{'name': 'level%d' % l, 'first': 96, 'count': 128} for l in LEVELS],
            'pictures': pics, 'data': []}


def write(path, value):
    """One item to a line."""
    out = ['{']
    keys = list(value)
    for k in keys:
        out.append(' "%s": [' % k)
        out += ['  ' + json.dumps(v) + (',' if i + 1 < len(value[k]) else '') for i, v in enumerate(value[k])]
        out.append(' ]' + (',' if k != keys[-1] else ''))
    out.append('}')
    with open(path, 'w') as f:
        f.write('\n'.join(out) + '\n')


def shared_c():
    _, _, coats, things = persons()
    o = ['/* tools/map/items.py writes this: where the shared pictures are in the region people. */', '#include "parts.h"', '',
         '/* The coats of the guards of kind 1 and of the others, for each level. */', 'const uint16_t coats_at[6][2] = {']
    o += ['    { %d, %d },' % tuple(coats[2 * i:2 * i + 2]) for i in range(6)]
    o += ['};', '', '/* The things 1 to 15, then the words FOUND and HOLDING. */', 'const uint16_t things_at[6][17] = {']
    o += ['    { ' + ', '.join(map(str, things[17 * i:17 * i + 17])) + ' },' for i in range(6)] + ['};', '']
    with open(os.path.join(ROOT, 'src', 'view', 'shared.c'), 'w') as f:
        f.write('\n'.join(o))


if __name__ == '__main__':
    shared_c()
    t = tables()
    write(os.path.join(ROOT, 'gfx', 'pictures.json'), t)
    for g in t['groups']:
        ps = [p for p in t['pictures'] if p['id'].split('/')[0] in g['pictures']]
        print(g['name'], len(ps), 'pictures', sum(p['width_bytes'] * 8 * p['height'] for p in ps), 'pixels,', g['pages'] * 8192, 'is the room')
