"""The pictures of the people, from the original.

    python3 tools/map/people.py OUT_FOLDER       sheets of every pose

A pose is an index, 0 to 63: the picture of the walk or action, plus 32 for the two
facings that are drawn from behind. It has an upper part and a lower part. A guard has a
third part on top of these, his own for each kind.
There the number to add is 25.
"""
import sys

import memory

POSES = 64
BODY = 0xA6C2                               # level 1: two offsets for each pose
WEAPONS = 0xBF02                            # offsets, after them the pictures
BACK = 32
# For the guards of kind 1 and 2 in each level: their offsets. The pictures are 100 on.
COATS = [(0x5EB1, 0x62BB), (0x5EB1, 0x62BB), (0x5EB1, 0x61F3), (0x5EB1, 0x639B), (0x5EB1, 0x639B), (0x5EB1, 0x639B)]
SHIFT = [(0x7BAB, 0x7BDD), (0x7B0A, 0x7B3C), (0x7ACC, 0x7AFE), (0x7C6B, 0x7C9D), (0x7C49, 0x7C7B), (0x7D4D, 0x7D7F)]


def word(m, a):
    return m[a] | m[a + 1] << 8


class Part:
    """flags, width in bytes, rows, address of the bytes. No picture: w is 0."""
    def __init__(self, m, a):
        self.at, self.flags, self.rows = a, m[a], m[a + 1]
        self.masked = bool(self.flags & 8)
        self.w = 0 if self.flags & 16 else self.flags & 7

    def size(self):
        return 2 + self.w * self.rows * (2 if self.masked else 1)

    def pixels(self, m):
        """0 clear, 1 white, 2 black, as they are in the file."""
        a, out = self.at + 2, []
        for _ in range(self.rows if self.w else 0):
            row = []
            for _ in range(self.w):
                bits, clear = (m[a], m[a + 1]) if self.masked else (m[a], 0)
                a += 2 if self.masked else 1
                row += [2 if bits >> b & 1 else 1 if clear >> b & 1 else 0 for b in range(7, -1, -1)]
            out.append(row)
        return out

    def left(self, mirrored):
        """The column where it starts, from that of the actor."""
        now = bool(self.flags & 128)
        f = self.flags
        if mirrored != now:
            now = not now
        return 0 if (now and f & 32) or (not now and f & 64) else 1


def body(m, pose, base=BODY):
    at = base + POSES * 4
    return [Part(m, at + word(m, base + 4 * pose + 2 * i)) for i in (0, 1)]


def coat(m, level, kind, pose):
    base = COATS[level - 1][kind - 1]
    p = Part(m, base + 100 + word(m, base + 2 * pose))
    v = m[SHIFT[level - 1][kind - 1] + pose]
    return p, v >> 6, v & 63


def weapon(m, n):
    return Part(m, WEAPONS + 36 + word(m, WEAPONS + 2 * n))


def main():
    from PIL import Image, ImageDraw
    m = memory.load(1)
    print('pairs of offsets end at %04x' % (BODY + POSES * 4))
    sheet = Image.new('RGB', (1600, 1300), (90, 130, 190))
    d = ImageDraw.Draw(sheet)

    def draw(part, mirrored, x, y):
        p = part.pixels(m)
        for j, row in enumerate(p):
            for i, v in enumerate(row[::-1] if mirrored else row):
                if v:
                    d.rectangle((x + i * 2, y + j * 2, x + i * 2 + 1, y + j * 2 + 1), fill=(255,) * 3 if v == 1 else (0, 0, 0))
    seen = {}
    for pose in range(POSES):
        x, y = pose % 16 * 100 + 10, pose // 16 * 140 + 14
        d.text((x, y - 13), '%d' % pose, fill=(255, 255, 0))
        dy = 0
        for p in body(m, pose):
            seen[p.at] = p
            mir = bool(p.flags & 128)
            draw(p, False, x + p.left(mir) * 16, y + dy * 2)
            dy += p.rows
    for n in range(18):
        p = weapon(m, n)
        x, y = n % 16 * 100 + 10, 600 + n // 16 * 100
        d.text((x, y - 13), 'w%d %02x %d' % (n, p.flags, p.rows), fill=(255, 255, 0))
        draw(p, False, x, y)
    y = 790
    for kind in (1, 2):
        for pose in range(50):
            p, sx, sy = coat(m, 1, kind, pose)
            x = pose % 25 * 62 + 6
            yy = y + pose // 25 * 110
            dy = 0
            for b in body(m, pose if pose < 25 else pose + 7):
                draw(b, False, x + b.left(bool(b.flags & 128)) * 16, yy + dy * 2)
                dy += b.rows
            for j, row in enumerate(p.pixels(m)):
                for i, v in enumerate(row):
                    if v:
                        xx, y2 = x + i * 2 + 16 * (p.left(bool(p.flags & 128)) * 0 + sx), yy + (j + sy) * 2
                        d.rectangle((xx, y2, xx + 1, y2 + 1), fill=(255, 220, 220) if v == 1 else (200, 0, 0))
        y += 240
    sheet.save(sys.argv[1] + '/people.png')
    print(len(seen), 'parts of bodies, bytes', sum(p.size() for p in seen.values()))
    a = sorted(seen)
    for i, j in zip(a, a[1:]):
        if i + seen[i].size() != j:
            print('gap at %04x to %04x' % (i + seen[i].size(), j))
    print('end %04x' % (a[-1] + seen[a[-1]].size()), 'widths', sorted({(p.w, p.masked) for p in seen.values()}), 'tallest', max(p.rows for p in seen.values()))


if __name__ == '__main__':
    main()
