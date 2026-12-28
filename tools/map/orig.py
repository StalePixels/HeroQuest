"""The original disk: its files, and where each byte of them is in the image.

The disk has 9 sectors of 512 bytes on each track, in order, and one track before
the directory. A file has a +3DOS header of 128 bytes, then its data, in
one piece on the disk apart from the track headers of the image.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
NAME = 'Hero Quest.dsk'
TRACK, HEAD, START = 4608, 256, 4608
# name: (first block of 1K, bytes of data, address when it runs)
FILES = {'SCREEN': (2, 6912, 0x4000), 'GAME': (9, 39934, 0x6400), 'LEV1': (49, 12286, 0xD000), 'LEV8': (62, 16382, 0xC000),
         'MUSIC': (79, 16382, 0xC000), 'SHOP': (96, 16382, 0xC000), 'PICS': (113, 3392, 0xC000), 'DISK': (117, 93, 0)}

with open(os.path.join(ROOT, 'original', NAME), 'rb') as _f:
    disk = _f.read()


def place(linear):
    """The offset in the image of a byte of the disk's data."""
    return HEAD + linear // TRACK * (TRACK + HEAD) + HEAD + linear % TRACK


def pieces(name, at=0, length=None):
    """[(offset, length)] in the image, for a part of a file's data."""
    block, size, _ = FILES[name]
    length = size - at if length is None else length
    assert 0 <= at and at + length <= size, (name, at, length)
    linear, out = START + block * 1024 + 128 + at, []
    while length:
        n = min(length, TRACK - linear % TRACK)
        out.append((place(linear), n))
        linear, length = linear + n, length - n
    return out


def data(name, at=0, length=None):
    return b''.join(disk[o:o + n] for o, n in pieces(name, at, length))


def memory(*names):
    """64K with these files at their addresses, the later over the earlier."""
    m = bytearray(65536)
    for n in names:
        a = FILES[n][2]
        m[a:a + FILES[n][1]] = data(n)
    return m
