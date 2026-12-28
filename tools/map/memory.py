"""The memory of the original, as a load of one level leaves it.

    python3 tools/map/memory.py LEVEL OUT      writes 65536 bytes, LEVEL is 1 to 6

Each level is one block of the tape with the whole program in it.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TAPE = os.path.join(HERE, '..', '..', 'original', 'LNINJA2.TAP')
FIRST, LENGTH = 0x5E00, 37778
PLACE = [7106 + 37803 * n for n in range(6)]
SCREEN = 169


def tape():
    with open(TAPE, 'rb') as f:
        return f.read()


def load(level):
    d = tape()
    m = bytearray(65536)
    m[0x4000:0x5B00] = d[SCREEN:SCREEN + 6912]
    m[FIRST:FIRST + LENGTH] = d[PLACE[level - 1]:PLACE[level - 1] + LENGTH]
    return m


if __name__ == '__main__':
    with open(sys.argv[2], 'wb') as f:
        f.write(load(int(sys.argv[1])))
