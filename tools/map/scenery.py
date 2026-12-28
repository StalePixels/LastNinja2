"""The scenery of a level: its pictures and its rooms, from the original.

    python3 tools/map/scenery.py OUT_FOLDER      sheets of every picture and every room
"""
import sys

import memory

# Places of the tables in each level: room offsets, picture offsets and their number.
ROOMS = [0xC07E, 0xBDF0, 0xCFB4, 0xC4AA, 0xC41A, 0xC109]
PICTURES = [0xCE6A, 0xCE34, 0xDC1A, 0xD2F6, 0xD1D6, 0xCE8C]
COUNTS = [0x48, 0x3B, 0x39, 0x31, 0x34, 0x3F]
DATA = [0xCEFA, 0xCEAA, 0xDC8C, 0xD358, 0xD23E, 0xCF0A]     # their bytes, right after the table
BASE = 0xC105           # where the table thinks that the bytes start
WIDE, HIGH = 224, 136   # the buffer. The view is 192 wide, from 32 on

CLEAR, WHITE, BLACK = 0, 1, 2


def word(m, a):
    return m[a] | m[a + 1] << 8


def picture_place(level, m, n):
    """(address, width in bytes, height, how) of picture n. how: or, mask, copy."""
    a = word(m, PICTURES[level - 1] + 2 * n) + DATA[level - 1] - BASE & 0xFFFF
    how = 'copy' if m[a] & 64 else 'mask' if m[a] & 128 else 'or'
    return a, m[a] & 63, m[a + 1] * 8, how


def picture(level, m, n):
    """Rows of CLEAR, WHITE and BLACK."""
    a, w, h, how = picture_place(level, m, n)
    out, a = [], a + 2
    for y in range(h):
        row = []
        for x in range(w):
            if how == 'mask':
                keep, bits, a = m[a], m[a + 1], a + 2
            else:
                bits, a = m[a], a + 1
                keep = 0xFF if how == 'or' else 0
            for b in range(7, -1, -1):
                row.append(BLACK if bits >> b & 1 else CLEAR if keep >> b & 1 else WHITE)
        out.append(row)
    return out


def room_place(level, m, n):
    return word(m, ROOMS[level - 1] + 2 * n) + ROOMS[level - 1] + 32


def room(level, m, n):
    """[(picture, mirrored, column, row, hidden)]"""
    a = room_place(level, m, n)
    return [(m[p] & 127, m[p] >> 7, m[p + 1] & 63, m[p + 2], m[p + 1] >> 6 & 1) for p in range(a + 1, a + 1 + 3 * m[a], 3)]


def draw(level, m, items, hidden=False):
    buf = [[WHITE] * WIDE for _ in range(HIGH)]
    for pic, mirror, col, row, hid in items:
        if hid and not hidden:
            continue
        for y, line in enumerate(picture(level, m, pic)):
            y += row * 8 - 64
            if 0 <= y < HIGH:
                for x, v in enumerate(line[::-1] if mirror else line):
                    x += col * 8
                    if v and x < WIDE:
                        buf[y][x] = v
    return buf


def main():
    from PIL import Image, ImageDraw
    colours = {CLEAR: (90, 130, 190), WHITE: (255, 255, 255), BLACK: (0, 0, 0)}

    def image(rows):
        im = Image.new('RGB', (len(rows[0]), len(rows)))
        im.putdata([colours[v] for r in rows for v in r])
        return im
    for level in range(1, 7):
        m = memory.load(level)
        total = 0
        sheet, x, y, tall = Image.new('RGB', (1600, 1700), (60, 60, 60)), 4, 14, 0
        d = ImageDraw.Draw(sheet)
        for n in range(COUNTS[level - 1]):
            a, w, h, how = picture_place(level, m, n)
            total += w * h * 8
            im = image(picture(level, m, n)).resize((w * 16, h * 2), 0)
            if x + im.width > 1596:
                x, y, tall = 4, y + tall + 16, 0
            sheet.paste(im, (x, y))
            d.text((x, y - 12), '%d %s' % (n, how[0]), fill=(255, 255, 0))
            x, tall = x + max(im.width, 34) + 6, max(tall, im.height)
        sheet.crop((0, 0, 1600, min(1700, y + tall + 4))).save('%s/pictures%d.png' % (sys.argv[1], level))
        sheet = Image.new('RGB', (4 * 392, 4 * 290), (60, 60, 60))
        d = ImageDraw.Draw(sheet)
        for n in range(16):
            try:
                im = image(draw(level, m, room(level, m, n))).crop((32, 0, 224, 136)).resize((384, 272), 0)
                sheet.paste(im, (n % 4 * 392, n // 4 * 290 + 14))
                d.text((n % 4 * 392, n // 4 * 290), 'room %d' % n, fill=(255, 255, 0))
            except IndexError:
                pass
        sheet.save('%s/rooms%d.png' % (sys.argv[1], level))
        print(level, 'pixels in pictures', total)


if __name__ == '__main__':
    main()
