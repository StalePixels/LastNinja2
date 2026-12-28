"""The pictures of the creatures and of the small things, for each level.

    python3 tools/map/creatures.py OUT_FOLDER       a sheet

parts(level) is a list of (name, address, column, rows down): what a name draws, in the
order of the original. Several parts can have one name.
"""
import sys

import memory
from people import Part, word


def parts(level):
    m = memory.load(level)
    out = []

    def add(name, at, col=0, down=0):
        out.append((name, at, col, down))
    if level == 1:
        for i in range(4):
            add('juggler%d' % i, word(m, 0x7FF9 + 2 * i))
            p = Part(m, word(m, 0x7FF9 + 2 * i))
            add('juggler%d' % i, 0xA164, 0, p.rows)
        add('boat', 0xA102)
        add('boat', 0xA0A0, 3)
        add('boatback', 0xA0A0)
        add('boatback', 0xA102, 3)
        add('bees0', 0xA246)
        add('bees1', 0xA260)
        stars, back = 0x803E, 0x802A
        for i in range(2):
            add('ball%d' % i, word(m, back + 2 * i))
    if level == 2:
        add('van', 0x9E04)
        add('van', 0x9D30, 2)
        stars = 0x7F3A
        for i in range(3):
            add('bottle%d' % i, word(m, 0x7F43 + 2 * i))
    if level == 3:
        for i in range(3):
            add('bat%d' % i, word(m, 0x7ED4 + 2 * i))
        for i in range(4):
            for c in range(3):
                add('crocodile%d' % i, 0xA1D4 + word(m, word(m, 0xA51A + 2 * i) + 2 * c), 3 * c)
        add('fire1', 0xA522)
        add('fire2', 0xA560)
        add('ashes', 0xA5B2)
        stars = 0x8059
        for i in range(3):
            add('bottle%d' % i, word(m, 0x8062 + 2 * i))
    if level == 4:
        for i in range(8):
            for c in range(2):
                at = 0xA02B + word(m, word(m, 0xA325 + 2 * i) + 2 * c)
                add('panther%d' % i, at, 3 * c, 0x1A if m[at] & 16 else 0x12)
        add('truck', 0xA335)
        add('truck', 0xA3C7, 3)
        stars = 0x80C8
    if level == 5:
        add('copter', 0xA12E, 3)
        add('copter', 0xA03E, 0)
        add('copter', 0xA076, 3)
        add('copter', 0xA0F6, 6)
        stars = 0x80A3
    if level == 6:
        for i in range(4):
            for c in range(2):
                add('flame%d' % i, 0xA3EB + word(m, word(m, 0xA63D + 2 * i) + 2 * c), 3 * c)
        add('copter', 0xA2EF, 0)
        add('copter', 0xA327, 3)
        add('copter', 0xA3A7, 6)
        stars = 0x81D1
    for i in range(2):
        add('star%d' % i, word(m, stars + 2 * i))
    splash = {1: 0x8114, 3: 0x813A}.get(level)
    if splash:
        for i in range(6):
            add('splash%d' % i, word(m, splash + 2 * i))
    return m, out


def main():
    from PIL import Image, ImageDraw
    sheet = Image.new('RGB', (1500, 1150), (90, 130, 190))
    d = ImageDraw.Draw(sheet)
    y = 14
    for level in range(1, 7):
        m, ps = parts(level)
        x, last, tall, big = 6, None, 0, 0
        for name, at, col, down in ps:
            p = Part(m, at)
            if name != last:
                x += big + 16 if last else 0
                big = 0
                if x > 1400:
                    x, y, tall = 6, y + tall + 18, 0
                d.text((x, y - 12), '%d %s' % (level, name), fill=(255, 255, 0))
                last = name
            for j, row in enumerate(p.pixels(m)):
                for i, v in enumerate(row):
                    if v:
                        X, Y = x + (i + 8 * col) * 2, y + (j + down) * 2
                        d.rectangle((X, Y, X + 1, Y + 1), fill=(255,) * 3 if v == 1 else (0, 0, 0))
            big = max(big, (col + p.w) * 16, 50)
            tall = max(tall, 2 * (down + p.rows))
            print(level, name, '%04x' % at, 'flags %02x' % p.flags, 'w', p.w, 'rows', p.rows, 'masked' if p.masked else '')
        y += tall + 18
    sheet.save(sys.argv[1] + '/creatures.png')


if __name__ == '__main__':
    main()
