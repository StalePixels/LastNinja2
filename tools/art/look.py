"""The colours of the game, and what every piece of the scenery is made of.

A Next colour has 3 bits for each of red, green and blue. A ramp has 8 shades, from dark
to light. The common colours have the indexes 0 to 95, and those of a level 96 to 223:
its 16 ramps.
"""

LEVEL_FIRST = 96
SHADOW = 95         # not a colour: the program makes the pixel under it 2 shades darker

# dark, middle, light: each r g b from 0 to 7
RAMPS = {
    'stone':   ((1, 1, 1), (3, 3, 3), (6, 6, 5)),
    'cool':    ((0, 1, 2), (2, 3, 4), (5, 6, 7)),
    'brick':   ((1, 0, 0), (4, 2, 1), (7, 5, 4)),
    'brown':   ((1, 0, 0), (3, 2, 1), (6, 4, 2)),
    'wood':    ((1, 1, 0), (4, 2, 1), (7, 5, 3)),
    'leaf':    ((0, 1, 0), (1, 3, 1), (4, 6, 2)),
    'autumn':  ((1, 1, 0), (4, 3, 0), (7, 6, 2)),
    'grass':   ((0, 1, 0), (2, 4, 1), (3, 5, 2)),
    'path':    ((2, 1, 1), (4, 3, 2), (6, 5, 4)),
    'water':   ((0, 0, 2), (0, 1, 4), (3, 5, 7)),
    'metal':   ((0, 0, 1), (2, 3, 4), (6, 7, 7)),
    'red':     ((1, 0, 0), (5, 0, 0), (7, 4, 3)),
    'gold':    ((2, 1, 0), (5, 4, 0), (7, 7, 3)),
    'blue':    ((0, 0, 2), (1, 2, 5), (4, 6, 7)),
    'white':   ((1, 1, 2), (4, 4, 5), (7, 7, 7)),
    'cream':   ((2, 1, 0), (5, 4, 3), (7, 7, 5)),
    'purple':  ((1, 0, 1), (3, 1, 3), (6, 4, 6)),
    'slate':   ((0, 0, 1), (1, 1, 2), (3, 3, 5)),
    'moss':    ((0, 1, 0), (2, 3, 2), (4, 5, 3)),
    'sludge':  ((0, 1, 1), (0, 3, 1), (4, 6, 3)),
    'night':   ((0, 0, 0), (0, 0, 1), (1, 1, 3)),
    'pink':    ((2, 0, 1), (5, 2, 3), (7, 5, 5)),
    'teal':    ((0, 1, 1), (1, 3, 3), (4, 6, 5)),
    'clay':    ((2, 0, 0), (5, 3, 1), (7, 6, 4)),
    'glass':   ((0, 0, 1), (0, 2, 3), (5, 7, 7)),
    'road':    ((0, 0, 0), (1, 1, 1), (3, 3, 3)),
    'pave':    ((2, 2, 2), (4, 4, 4), (6, 6, 6)),
    'carpet':  ((1, 0, 1), (3, 0, 1), (5, 2, 2)),
}

# The common colours: 0 to 15 for all, 16 to 31 the ninja, 32 to 47 and 48 to 63 the
# same places for the guards of the first and the other kinds, 64 to 95 the rest.
COMMON = [
    (0, 0, 0), (1, 1, 1), (2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 5), (6, 6, 6), (7, 7, 7),
    (0, 2, 0), (0, 4, 1), (1, 6, 2), (4, 7, 4), (3, 0, 0), (5, 0, 0), (7, 1, 1), (7, 4, 3),
    # cloth: 5, skin: 4, white: 2, belt: 2, cap or hair: 3
    (0, 0, 1), (0, 0, 2), (1, 1, 3), (2, 2, 4), (3, 3, 5), (3, 1, 0), (5, 3, 2), (6, 4, 3), (7, 5, 4), (5, 5, 6), (7, 7, 7), (4, 0, 0), (7, 1, 1), (0, 0, 1), (1, 1, 3), (3, 3, 5),
    (0, 0, 1), (0, 1, 3), (0, 2, 4), (1, 3, 5), (2, 4, 6), (3, 1, 0), (5, 3, 2), (6, 4, 3), (7, 5, 4), (5, 5, 6), (7, 7, 7), (1, 1, 1), (5, 5, 0), (0, 1, 2), (0, 2, 4), (2, 4, 7),
    (1, 0, 0), (2, 1, 0), (3, 2, 1), (4, 3, 1), (5, 4, 2), (3, 1, 0), (5, 3, 2), (6, 4, 3), (7, 5, 4), (5, 5, 6), (7, 7, 7), (1, 1, 1), (5, 5, 0), (2, 0, 0), (4, 1, 0), (6, 3, 1),
    # yellow 4, cyan 4, steel 4, fire 4
    (2, 1, 0), (5, 3, 0), (7, 5, 0), (7, 7, 3), (0, 1, 2), (0, 3, 4), (0, 5, 6), (3, 7, 7), (1, 1, 2), (3, 3, 4), (5, 5, 6), (7, 7, 7), (5, 0, 0), (7, 3, 0), (7, 5, 0), (7, 7, 4),
    # water 4, green 4, brown 4, free 4
    (0, 1, 3), (1, 3, 5), (3, 5, 7), (6, 7, 7), (0, 1, 0), (1, 3, 1), (2, 4, 1), (4, 6, 2), (1, 0, 0), (3, 1, 0), (4, 2, 1), (6, 4, 2), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0),
]


def shade(name, i):
    a, b, c = RAMPS[name]
    p, q, t = (a, b, i / 3.5) if i < 3.5 else (b, c, (i - 3.5) / 3.5)
    return tuple(int(round(p[k] + (q[k] - p[k]) * t)) for k in range(3))


def ramp(level, name):
    return LEVEL_FIRST + 8 * LEVELS[level]['ramps'].index(name)


def palette(level):
    """768 bytes. A level of 7 is 255."""
    out = list(COMMON)
    for name in LEVELS[level]['ramps'] if level else []:
        out += [shade(name, i) for i in range(8)]
    out += [(0, 0, 0)] * (256 - len(out))
    out[227] = (7, 0, 7)
    return [int(v * 255 / 7 + .5) for c in out for v in c]


TREE = ('leaf', {'fill': 2, 'parts': [('solid & (y > 20)', 'brown', 1)]})


def line(of, shade=1):
    return ('line', {'of': of, 'shade': shade})


# A level: its ramps; what each picture is made of; the ground of each room (ramp and
# shade); and in `swap` the pictures that are another thing in one room: {(room, picture):
# (from, to)}, two ramps. To None is a shadow.
LEVELS = {
    1: {
        'ramps': ['stone', 'brick', 'brown', 'wood', 'leaf', 'grass', 'path', 'water', 'metal', 'red', 'gold', 'white', 'cream', 'slate', 'autumn', 'night'],
        'pictures': {
            0: TREE, 1: TREE, 2: 'brown', 3: 'shadow', 4: 'white', 5: 'shadow', 6: 'shadow', 7: 'shadow',
            8: 'wood', 9: 'wood', 10: 'wood', 11: 'wood', 12: 'brick', 13: 'brick', 14: ('red', {'parts': [('y > 22', 'cream', 0)]}), 15: 'wood',
            16: 'path', 17: 'path', 18: 'red', 19: 'gold', 20: 'red', 21: 'gold', 22: 'metal', 23: line('leaf'), 24: 'metal', 25: line('leaf'),
            26: line('brown', 2), 27: line('brown', 2), 28: 'red', 29: 'gold', 30: 'path', 31: 'path', 32: 'path', 33: 'path', 34: 'white',
            35: ('red', {'parts': [('(s > 4) & (x > 14)', 'cream', 0)]}), 36: ('red', {'parts': [('y < 7', 'cream', 0)]}), 37: 'metal', 38: 'gold', 39: 'metal', 40: 'gold', 41: 'slate', 42: 'gold',
            43: 'metal', 44: 'leaf', 45: 'metal', 46: 'metal', 47: line('leaf'), 48: 'stone', 49: 'stone', 50: 'stone', 51: 'stone',
            52: ('stone', {'parts': [('x > 22', 'brown', 0)]}), 53: 'stone', 54: 'stone', 55: 'metal',
            56: 'path', 57: 'brick', 58: 'slate', 59: 'stone', 60: 'stone', 61: 'water', 62: 'water', 63: 'water', 64: 'water', 65: line('brown', 1), 66: 'slate',
            67: 'shadow', 68: 'shadow', 69: ('wood', {}), 70: 'gold', 71: 'gold',
        },
        'ground': {i: ('grass', 5) for i in range(16)} | {0: ('wood', 6), 1: ('wood', 6), 2: ('wood', 6), 9: ('path', 6), 10: ('path', 6)},
        'swap': {(r, p): ('water', 'night') for r in range(12) for p in (61, 62, 63, 64)}
        | {(r, p): ('path', None) for r in (9, 10) for p in (16, 17)},
    },
    2: {
        'ramps': ['stone', 'brick', 'brown', 'cream', 'leaf', 'pave', 'road', 'glass', 'metal', 'red', 'gold', 'white', 'clay', 'slate', 'teal', 'blue'],
        'pictures': {
            0: ('red', {'parts': [('y > 22', 'cream', 0)]}), 1: 'metal', 2: 'cream', 3: 'metal', 4: 'metal', 5: 'gold', 6: 'glass', 7: 'glass', 8: 'glass', 9: 'white', 10: 'gold', 11: 'metal',
            12: line('red', 3), 13: line('red', 3), 14: 'teal', 15: 'metal', 16: 'metal', 17: 'pave', 18: 'red', 19: 'red', 20: 'metal', 21: 'metal', 22: 'stone', 23: 'stone',
            24: 'leaf', 25: ('leaf', {'parts': [('(y > 26) & black', 'brown', 1)]}), 26: line('leaf', 3), 27: 'red', 28: 'blue', 29: ('blue', {}), 30: 'pave',
            31: 'clay', 32: 'road', 33: 'cream', 34: 'cream', 35: line('pave', 1), 36: 'pave', 37: 'brick', 38: 'brick', 39: 'metal', 40: 'pave', 41: 'pave', 42: 'brick', 43: 'stone', 44: 'stone',
            45: 'pave', 46: 'red', 47: 'white', 48: 'cream', 49: 'blue', 50: 'brown', 51: 'metal', 52: 'brown', 53: line('road', 1), 54: 'teal', 55: line('leaf', 1), 56: line('pave', 1), 57: 'metal', 58: ('pave', {}),
        },
        'ground': {i: ('pave', 5) for i in range(16)},
        'swap': {},
    },
    3: {
        'ramps': ['stone', 'brick', 'brown', 'moss', 'leaf', 'pave', 'sludge', 'night', 'metal', 'red', 'gold', 'white', 'clay', 'slate', 'teal', 'path'],
        'pictures': {n: 'moss' for n in range(57)} | {n: ('night', {'parts': [('s > 2', 'moss', 0)]}) for n in (6, 7, 8, 9, 10, 12, 13, 14, 18, 19, 25, 28, 29, 31, 32, 33, 34, 48, 50, 52)} | {
            1: 'metal', 2: 'leaf', 3: 'sludge', 11: 'metal', 15: 'metal', 16: 'metal', 17: 'moss', 20: 'metal', 21: 'metal', 22: 'clay', 23: 'clay', 24: 'clay', 26: 'sludge', 27: 'sludge',
            30: 'path', 35: line('path', 1), 36: 'path', 37: 'stone', 38: 'stone', 39: 'metal', 40: 'path', 41: 'path', 42: 'stone', 43: 'moss', 44: 'moss', 45: 'path', 46: line('leaf', 2),
            47: 'gold', 49: 'gold', 51: line('path', 1), 53: 'brown', 54: line('path', 1), 55: ('path', {}), 56: 'metal',
        },
        'ground': {i: ('path', 5) for i in range(16)},
        'swap': {},
    },
    4: {
        'ramps': ['stone', 'brick', 'brown', 'wood', 'leaf', 'pave', 'cream', 'night', 'metal', 'red', 'gold', 'white', 'clay', 'slate', 'teal', 'pink'],
        'pictures': {
            0: 'metal', 1: 'teal', 2: 'teal', 3: 'metal', 4: 'metal', 5: 'wood', 6: 'metal', 7: 'cream', 8: 'wood', 9: 'brown', 10: 'clay', 11: 'white', 12: ('metal', {}), 13: 'metal', 14: 'red', 15: 'red', 16: 'gold',
            17: 'gold', 18: 'clay', 19: 'metal', 20: 'wood', 21: line('teal', 4), 22: 'clay', 23: 'red', 24: 'cream', 25: 'cream', 26: 'wood', 27: 'wood', 28: 'metal', 29: 'metal', 30: 'pave', 31: 'metal', 32: 'metal',
            33: 'brick', 34: 'brick', 35: 'clay', 36: 'pave', 37: line('pave', 1), 38: ('stone', {}), 39: 'pave', 40: line('pave', 1), 41: 'cream', 42: 'cream', 43: 'night', 44: 'metal', 45: 'metal', 46: 'gold', 47: 'pave', 48: ('pave', {}),
        },
        'ground': {i: ('pave', 5) for i in range(16)} | {5: ('wood', 5), 10: ('cream', 5), 11: ('cream', 5)},
        'swap': {},
    },
    5: {
        'ramps': ['stone', 'brick', 'brown', 'wood', 'leaf', 'pave', 'cream', 'night', 'metal', 'red', 'gold', 'white', 'clay', 'glass', 'teal', 'carpet'],
        'pictures': {
            0: 'teal', 1: 'teal', 2: 'wood', 3: 'wood', 4: 'wood', 5: 'metal', 6: 'red', 7: 'cream', 8: 'white', 9: 'white', 10: 'metal', 11: ('leaf', {'parts': [('y > 14', 'clay', 0)]}), 12: ('white', {'parts': [('(x > 5) & (x < 42) & (s < 7) & (y > 8) & (y < 86)', 'glass', 0)]}),
            13: 'white', 14: 'pave', 15: 'white', 16: 'cream', 17: 'cream', 18: 'metal', 19: 'brown', 20: ('gold', {'parts': [('(s > 5) & (x > 5) & (x < 58)', 'cream', 0)]}),
            21: line('brown', 1), 22: line('red', 2), 23: line('teal', 2), 24: ('leaf', {'parts': [('y > 64', 'clay', 0)]}), 25: 'leaf', 26: 'clay', 27: 'carpet', 28: 'wood', 29: 'clay', 30: 'wood', 31: 'white',
            32: 'brick', 33: 'brick', 34: 'pave', 35: 'wood', 36: 'pave', 37: 'metal', 38: 'pave', 39: line('pave', 1), 40: 'night', 41: 'teal', 42: 'red', 43: 'red', 44: 'metal', 45: 'white', 46: 'white', 47: 'pave',
            48: ('white', {'parts': [('(x > 6) & (x < 40) & (y > 8) & (y < 86) & (s < 6)', 'glass', 0)]}), 49: 'metal', 50: 'pave', 51: 'night',
        },
        'ground': {i: ('carpet', 5) for i in range(16)} | {6: ('pave', 5), 7: ('pave', 5), 8: ('wood', 5), 9: ('pave', 5), 10: ('glass', 5), 11: ('glass', 5), 12: ('glass', 5), 13: ('pave', 5), 14: ('pave', 5)},
        'swap': {},
    },
    6: {
        'ramps': ['stone', 'brick', 'brown', 'wood', 'leaf', 'pave', 'cream', 'night', 'metal', 'red', 'gold', 'white', 'clay', 'glass', 'slate', 'carpet'],
        'pictures': {
            0: 'stone', 1: 'stone', 2: ('stone', {}), 3: 'stone', 4: 'slate', 5: ('white', {'parts': [('(s < 5)', 'glass', 0)]}), 6: 'night', 7: 'night', 8: 'night', 9: 'red', 10: 'pave', 11: 'white',
            12: ('white', {'fill': 5, 'parts': [('(s > 5) & (x > 6) & (y > 6)', 'glass', 0)]}), 13: ('white', {'fill': 5, 'parts': [('(s > 5) & (x < 40) & (y > 6)', 'glass', 0)]}), 14: 'wood', 15: 'metal', 16: ('gold', {'parts': [('(s > 5) & (x > 4) & (x < 42)', 'glass', 1)]}),
            17: 'wood', 18: 'wood', 19: 'wood', 20: 'wood', 21: 'wood', 22: 'gold', 23: 'metal', 24: 'metal', 25: 'white', 26: 'brown', 27: 'wood', 28: 'gold', 29: 'brown', 30: 'carpet', 31: 'cream', 32: 'cream', 33: 'stone', 34: 'metal',
            35: ('leaf', {'parts': [('y > 48', 'clay', 0)]}), 36: 'leaf', 37: 'clay', 38: 'cream', 39: 'white', 40: 'wood', 41: line('cream', 2), 42: 'slate', 43: 'night', 44: 'pave', 45: line('gold', 4), 46: 'red', 47: line('white', 3),
            48: 'clay', 49: line('pave', 1), 50: 'gold', 51: ('metal', {}), 52: 'gold', 53: 'gold', 54: 'gold', 55: 'gold', 56: 'metal', 57: 'white', 58: 'cream', 59: 'gold', 60: 'metal', 61: 'metal', 62: 'gold',
        },
        'ground': {i: ('pave', 5) for i in range(16)} | {0: ('glass', 5), 1: ('glass', 5), 2: ('carpet', 5), 3: ('carpet', 5), 4: ('wood', 5), 5: ('wood', 5), 7: ('carpet', 5), 8: ('wood', 5)},
        'swap': {},
    },
}


# --- people, weapons, creatures and things -----------------------------------
# Creatures: for each level and picture, or first letters of its name in creatures.py: the
# ramp of its dark parts and the one of its light parts, common colours by their first
# index: 64 yellow, 68 cyan, 72 steel, 76 fire, 80 water, 84 green, 88 brown.
CREATURES = {
    'juggler': ('slate', 'cream', 1), 'boat': ('red', 'white', 1), 'bees': (64, 64, 1), 'ball': (76, 76, 0), 'star': (72, 72, 1), 'splash': (80, 80, 0),
    'van': ('metal', 'red', 1), 'bottle': (84, 84, 0), 'bat': (72, 72, 1), 'crocodile': (84, 'gold', 1), 'fire': (76, 76, 0), 'ashes': (0, 0, 0),
    'panther': ('night', 'night', 1), 'truck': ('gold', 'gold', 0), 'copter': ('metal', 'red', 0), 'flame': (76, 76, 0), 'fan': ('metal', 'metal', 1), 'burner': ('gold', 'gold', 0), 'gas': (64, 64, 0),
}
ICONS = {}
