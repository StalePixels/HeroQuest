#!/usr/bin/env python3
"""Paints the figures, the chest, the throne and the arrow.

The ink of the original is the drawing: it stays the dark line, and the outline is
black. The light areas get the colour of what they are, from bands of rows and
columns for each kind of figure, and light from the upper left.
"""
import os
import sys

from PIL import Image

import palette
import tone

ROOT = tone.ROOT

# Bands: (first row, row after, first column, column after, ramp). The first that has a place counts.
KINDS = {
    'goblin': [(0, 9, 0, 14, 'red'), (18, 24, 4, 20, 'wood'), (0, 40, 0, 24, 'orc')],
    'orc': [(1, 9, 11, 24, 'steel'), (8, 13, 12, 24, 'steel'), (22, 27, 3, 20, 'red'), (32, 40, 0, 24, 'wood'), (0, 40, 0, 24, 'green')],
    'fimir': [(0, 8, 18, 24, 'steel'), (18, 26, 7, 17, 'wood'), (0, 40, 0, 24, 'orc')],
    'warrior': [(6, 13, 0, 9, 'steel'), (17, 23, 6, 18, 'red'), (0, 40, 0, 24, 'slate')],
    'skeleton': [(0, 6, 0, 24, 'steel'), (6, 34, 20, 24, 'wood'), (0, 40, 0, 24, 'bone')],
    'zombie': [(0, 9, 6, 17, 'orc'), (8, 22, 9, 16, 'red'), (20, 33, 12, 24, 'blue'), (9, 33, 4, 12, 'blue'), (0, 40, 0, 24, 'orc')],
    'mummy': [(0, 40, 0, 24, 'bone')],
    'sorcerer': [(2, 9, 7, 16, 'bone'), (14, 19, 7, 17, 'gold'), (0, 40, 0, 24, 'purple')],
    'barbarian_front': [(0, 11, 5, 17, 'hair'), (17, 27, 6, 18, 'wood'), (32, 36, 0, 24, 'wood'), (0, 40, 0, 24, 'skin')],
    'barbarian_back': [(3, 13, 6, 18, 'hair'), (17, 25, 6, 18, 'wood'), (32, 36, 0, 24, 'wood'), (0, 40, 0, 24, 'skin')],
    'dwarf_front': [(0, 5, 4, 20, 'steel'), (5, 10, 6, 18, 'beard'), (10, 18, 7, 18, 'gold'), (18, 23, 4, 20, 'wood'), (24, 32, 0, 24, 'wood'), (0, 40, 0, 24, 'blue')],
    'dwarf_back': [(0, 5, 6, 18, 'steel'), (5, 12, 2, 23, 'blue'), (12, 18, 4, 21, 'gold'), (24, 32, 0, 24, 'wood'), (0, 40, 0, 24, 'blue')],
    'elf_front': [(0, 3, 6, 17, 'gold'), (3, 8, 9, 17, 'skin'), (0, 9, 5, 19, 'gold'), (0, 17, 19, 24, 'wood'), (13, 19, 0, 7, 'skin'), (8, 19, 0, 24, 'green'),
                  (18, 30, 0, 24, 'cloth'), (0, 40, 0, 24, 'wood')],
    'elf_back': [(0, 9, 6, 18, 'gold'), (0, 9, 18, 24, 'wood'), (0, 9, 0, 6, 'wood'), (9, 17, 0, 24, 'green'), (16, 27, 0, 24, 'cloth'), (0, 40, 0, 24, 'wood')],
    'wizard_front': [(0, 8, 0, 9, 'skin'), (2, 10, 9, 20, 'grey'), (5, 40, 20, 24, 'wood'), (10, 15, 6, 14, 'skin'), (0, 40, 0, 24, 'purple')],
    'wizard_back': [(0, 5, 7, 19, 'grey'), (4, 9, 7, 19, 'hair'), (0, 40, 0, 24, 'purple')],
}


def kind_of(n):
    if n < 8:
        return ['goblin', 'orc', 'fimir', 'warrior', 'skeleton', 'zombie', 'mummy', 'sorcerer'][n]
    who, way = divmod(n - 16, 12)
    return ['barbarian', 'dwarf', 'elf', 'wizard'][who] + ('_front' if way < 6 else '_back')


def swords(n, p):
    """The upright of a sword, bow or staff: a long light column with ink on both sides."""
    h, out = len(p), set()
    for x in range(1, 23):
        y = 0
        while y < h:
            a = y
            while y < h and not p[y][x] and p[y][x - 1] and (x == 23 or p[y][x + 1]):
                y += 1
            if y - a >= 7:
                out |= {(x, k) for k in range(a, y)}
            y += 1
    return out


def paint(p, bands, metal=None, metal_at=(), feet=True):
    h, w = len(p), len(p[0])
    out = tone.outside(p)
    if feet:                        # the floor between two legs, over the shadow
        for area in tone.patches(p, 0):
            low = max(y for _, y in area)
            if len(area) >= 14 and low >= h - 8 and min(y for _, y in area) > h * .52 and all(x not in (0, w - 1) for x, _ in area):
                if sum(y >= low - 1 for _, y in area) >= 13:         # a leg is narrow where it meets the foot
                    for x, y in area:
                        out[y][x] = True
    t = tone.tones(p)
    im = [[palette.CLEAR] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if out[y][x]:
                continue
            ramp = metal if (x, y) in metal_at else next(r for a, b, c, d, r in bands if a <= y < b and c <= x < d)
            edge = any(not (0 <= x + dx < w and 0 <= y + dy < h) or out[y + dy][x + dx] for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            light = 6.4 - 5.6 * t[y][x]
            if not p[y][x]:
                up, left = y == 0 or p[y - 1][x], x == 0 or p[y][x - 1]
                down, right = y == h - 1 or p[y + 1][x], x == w - 1 or p[y][x + 1]
                light += .5 * (up + left) - .7 * (down + right)
            if ramp == 'hair':
                ramp, light = 'wood', light * .7 + .6
            if p[y][x] and edge:
                im[y][x] = 0 if y < h - 4 or not feet else 1
            else:
                im[y][x] = palette.shade(ramp, light)
    return im


def save(ident, im):
    path = os.path.join(ROOT, 'art', *ident.split('/')) + '.png'
    os.makedirs(os.path.dirname(path), exist_ok=True)
    out = Image.new('P', (len(im[0]), len(im)))
    out.putpalette(palette.colours())
    out.putdata([v for r in im for v in r])
    out.save(path)


def main():
    for ident in tone.ITEMS:
        if ident.startswith('figures/'):
            n = int(ident[-2:])
            p = tone.picture(ident)
            kind = kind_of(n)
            metal = {'barbarian': 'steel', 'elf': 'wood', 'wizard': 'wood', 'zombie': 'blue', 'dwarf': 'wood'}.get(kind.split('_')[0])
            save(ident, paint(p, KINDS[kind], metal, swords(n, p) if metal else ()))
    chest = [(0, 40, 15, 24, 'wood'), (0, 40, 0, 24, 'wood')]
    im = paint(tone.picture('things/chest'), chest, feet=False)
    for y, row in enumerate(im):            # bands of iron, and a lock
        for x, v in enumerate(row):
            if v != palette.CLEAR and v and x in (3, 4, 15, 16):
                row[x] = v - palette.RAMPS['wood'][0] + palette.RAMPS['gold'][0]
    save('things/chest', im)
    save('things/throne', paint(tone.picture('things/throne'), [(20, 40, 0, 24, 'red'), (0, 40, 0, 24, 'gold')], feet=False))
    p = tone.rows(tone.data('pointer/arrow'), 3, 8)
    # the arrow is ink with a light edge
    im = [[palette.CLEAR] * 24 for _ in range(8)]
    for y in range(8):
        for x in range(24):
            if p[y][x]:
                im[y][x] = palette.shade('gold', 6 - y * .4)
            elif any(0 <= y + b < 8 and 0 <= x + a < 24 and p[y + b][x + a] for a in (-1, 0, 1) for b in (-1, 0, 1)):
                im[y][x] = 0
    save('pointer/arrow', im)


if __name__ == '__main__':
    main()
