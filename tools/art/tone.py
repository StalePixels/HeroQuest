"""What the bits of the original say: tones, outlines and what is inside.

A picture here is a list of rows of 0 and 1, where 1 is ink.
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402

with open(os.path.join(ROOT, 'tools', 'map', 'map.json')) as _f:
    ITEMS = {i['id']: i for i in json.load(_f)}


def data(ident):
    return b''.join(orig.disk[p['offset']:p['offset'] + p['length']] for p in ITEMS[ident]['pieces'])


def rows(d, width_bytes, height, at=0):
    return [[d[at + y * width_bytes + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(width_bytes * 8)] for y in range(height)]


def picture(ident):
    i = ITEMS[ident]
    return rows(data(ident), i['width_bytes'], i['height'])


def screen(d):
    """(bits, colours of the 768 cells)"""
    bits = [[d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(256)] for y in range(192)]
    return bits, d[6144:6912]


def tones(p):
    """How much of each place is ink, 0 to 1. A dot pattern becomes an even tone, and a line stays a line."""
    h, w = len(p), len(p[0])

    def at(x, y):
        return p[max(0, min(h - 1, y))][max(0, min(w - 1, x))]
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            own = p[y][x]
            soft = sum(at(x + dx, y + dy) * (2 - abs(dx)) * (2 - abs(dy)) for dy in (-1, 0, 1) for dx in (-1, 0, 1)) / 16
            wide = sum(at(x + dx, y + dy) for dy in range(-2, 3) for dx in range(-2, 3)) / 25
            beside = [at(x - 1, y), at(x + 1, y), at(x, y - 1), at(x, y + 1)]
            same = beside.count(own)
            if same == 0:                                   # a dot, or a hole in a pattern
                row.append(.5 * soft + .5 * wide)
            elif same == 1 and beside[0] == beside[1] != own or same == 1 and beside[2] == beside[3] != own:
                row.append(.45 * own + .55 * soft)
            else:
                row.append(.8 * own + .2 * soft)
        out.append(row)
    return out


def outside(p, close=1):
    """The places that are outside of what is drawn: True. Gaps of an outline up to 2 * close are shut."""
    h, w, c = len(p), len(p[0]), close
    H, W = h + 2 * c + 2, w + 2 * c + 2
    big = [[any(0 <= y - c - 1 + dy < h and 0 <= x - c - 1 + dx < w and p[y - c - 1 + dy][x - c - 1 + dx]
                for dy in range(-c, c + 1) for dx in range(-c, c + 1)) for x in range(W)] for y in range(H)]
    out, todo = [[False] * W for _ in range(H)], [(0, 0)]
    while todo:
        x, y = todo.pop()
        if 0 <= x < W and 0 <= y < H and not out[y][x] and not big[y][x]:
            out[y][x] = True
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    # grown back by what the closing took, but never over ink
    return [[not p[y][x] and any(0 <= y + c + 1 + dy < H and 0 <= x + c + 1 + dx < W and out[y + c + 1 + dy][x + c + 1 + dx]
                                 for dy in range(-c, c + 1) for dx in range(-c, c + 1)) for x in range(w)] for y in range(h)]


def patches(p, value):
    """The connected areas of a value: lists of (x, y)."""
    h, w = len(p), len(p[0])
    seen, out = set(), []
    for y in range(h):
        for x in range(w):
            if p[y][x] != value or (x, y) in seen:
                continue
            area, todo = [], [(x, y)]
            seen.add((x, y))
            while todo:
                a, b = todo.pop()
                area.append((a, b))
                for q in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                    if 0 <= q[0] < w and 0 <= q[1] < h and q not in seen and p[q[1]][q[0]] == value:
                        seen.add(q)
                        todo.append(q)
            out.append(area)
    return out
