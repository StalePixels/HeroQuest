#!/usr/bin/env python3
"""Paints what a room is made of: walls, doors, floor cells and furniture.

Ink is the dark line, as in the figures. The stone has the indexes of the set
`room`, and the program gives them the colour of each room.
"""
import palette
import tone
from figures import save

S = palette.shade


def stone(p, ramp, joint, bright, slope):
    """A wall. Its outline is a parallelogram: what is outside stays clear. `slope` is 1 when it goes up to the right."""
    h, w = len(p), len(p[0])
    t = tone.tones(p)
    im = [[palette.CLEAR] * w for _ in range(h)]
    for x in range(w):
        top = (w - 1 - x) // 2 if slope > 0 else x // 2
        for y in range(top, min(h, top + 39)):
            level = bright - (bright - .8) * t[y][x]
            if not p[y][x]:
                level += .5 * (p[max(0, y - 1)][x]) - .6 * (p[min(h - 1, y + 1)][x])
            if y == top:
                level = bright + .8
            level -= .035 * (y - top)               # darker to the floor
            im[y][x] = S(ramp, level)
    return im


def door(p, slope, is_open, arch):
    """A door in its frame. The frame is arch stone, the leaf is wood, and an open one shows the dark or, in an arch, the room."""
    h, w = len(p), len(p[0])
    t = tone.tones(p)
    out = tone.outside(p, 1)
    im = [[palette.CLEAR] * w for _ in range(h)]
    # the opening: what is far from the outline
    for y in range(h):
        for x in range(w):
            top = (w - 1 - x) // 2 if slope > 0 else x // 2
            if not (top <= y < top + 39):
                continue
            if arch and out[y][x]:
                continue
            u, v = x, y - top                       # as if the wall were flat
            arc = 0 if 7 <= u <= 16 else (2 if 5 <= u <= 18 else 5)
            inside = 5 <= u <= 18 and v >= 5 + arc
            if inside and is_open:
                im[y][x] = palette.CLEAR if arch else S('dark', 3.5 - v * .08)
            elif inside:
                level = 5.6 - 4.6 * t[y][x]
                im[y][x] = S('iron', 4) if v in (13, 28) and not p[y][x] else S('door', level)
            else:
                im[y][x] = S('arch', 6.6 - 5.4 * t[y][x])
    return im


def diamond(ident):
    d, at, out = tone.data(ident), 0, []
    for y in range(24):
        n = (4, 5, 6, 6, 5, 4)[y >> 2]
        out.append(tone.rows(d, n, 1, at)[0] + [0] * (48 - 8 * n))
        at += n
    return out


def inside(x, y):
    """The cell: 48 x 24, with its tip at (24, 0)."""
    return abs(x - 23.5) / 2 + abs(y - 11.5) <= 12.1


def floor(name, p):
    t = tone.tones(p)
    im = [[palette.CLEAR] * 48 for _ in range(24)]
    for y in range(24):
        for x in range(48):
            if not inside(x, y):
                continue
            rim = 12.1 - (abs(x - 23.5) / 2 + abs(y - 11.5))
            if name == 'plain':
                level = 5 - 3.6 * t[y][x] if rim > 1 else 1.6
                if 1 < rim <= 2 and (y < 12):
                    level += .8                     # the edge that has the light
                im[y][x] = S('floor', level)
            elif name == 'pit':
                im[y][x] = S('floor', 2) if rim <= 1 else S('dark', 5 - rim * .7 - 1.5 * t[y][x])
            elif name == 'blocked':
                im[y][x] = S('wall', 6.2 - 5.2 * t[y][x])
            else:
                im[y][x] = S('arch', 6.6 - 5.4 * t[y][x])
    return im


# What a piece is made of: bands as in figures.py.
WOOD = [(0, 60, 0, 48, 'wood')]
STONE = [(0, 60, 0, 48, 'slate')]
FURNITURE = {
    'table1': WOOD, 'table2': WOOD, 'rack1': [(0, 22, 0, 48, 'beard'), (0, 60, 0, 48, 'wood')], 'rack2': [(0, 22, 0, 48, 'beard'), (0, 60, 0, 48, 'wood')],
    'bench1': WOOD, 'bench2': WOOD, 'bench3': WOOD, 'spellbook': [(3, 20, 14, 38, 'bone'), (0, 60, 0, 48, 'purple')], 'tomb': STONE,
    'cupboard1': WOOD, 'cupboard2': WOOD, 'armoury1': [(0, 60, 0, 48, 'steel')], 'armoury2': [(0, 60, 0, 48, 'steel')],
}


def books(p, left):
    """A bookcase: wood, with rows of books of all colours in its front."""
    im = furniture(p, WOOD)
    ramps = ['red', 'blue', 'green', 'gold', 'purple', 'cyan']
    h, w = len(p), len(p[0])
    for y in range(h):
        for x in range(w):
            if im[y][x] == palette.CLEAR or p[y][x]:
                continue
            v = y - (w - 1 - x) // 2 if not left else y - x // 2      # rows along the slope of the front
            if 9 <= v <= 27 and (12 <= x <= w - 7 if not left else 6 <= x <= w - 13):
                im[y][x] += palette.RAMPS[ramps[(x // 3 * 5 + v // 9) % 6]][0] - palette.RAMPS['wood'][0] - 1
    return im


def fire(p):
    """A hearth: stone, with flames where the original has them."""
    im = furniture(p, STONE)
    h, w = len(p), len(p[0])
    for y in range(h):
        for x in range(w):
            if im[y][x] == palette.CLEAR:
                continue
            if 17 <= y <= 38 and 9 <= x <= 30:
                level = (im[y][x] - palette.RAMPS['slate'][0]) * .9 + (y - 17) * .06
                im[y][x] = S('fire', level)
    return im


def furniture(p, bands):
    h, w = len(p), len(p[0])
    out, t = tone.outside(p), tone.tones(p)
    im = [[palette.CLEAR] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if out[y][x]:
                continue
            ramp = next(r for a, b, c, d, r in bands if a <= y < b and c <= x < d)
            edge = any(not (0 <= x + dx < w and 0 <= y + dy < h) or out[y + dy][x + dx] for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            level = 5.4 - 4.6 * t[y][x] if ramp in ('wood', 'purple', 'beard') else 6 - 5 * t[y][x]
            im[y][x] = 0 if edge and p[y][x] else S(ramp, level)
    return im


def main():
    names = [i.split('/')[1] for i in tone.ITEMS if i.startswith('walls/')]
    for n in names:
        p = tone.picture('walls/' + n)
        slope = 1 if n in ('wall_left', 'door_right_shut', 'door_right_open', 'arch_left_shut', 'arch_left_open') else -1
        if n.startswith('wall'):
            save('walls/' + n, stone(p, 'wall', 'joint', 4.6 if slope > 0 else 6.2, slope))
        else:
            save('walls/' + n, door(p, slope, n.endswith('open'), n.startswith('arch')))
    for i in tone.ITEMS:
        kind, name = i.split('/')
        if kind == 'floor':
            im, at = floor(name, diamond(i)), 0
            for n, (width, height) in enumerate([(4, 4), (5, 4), (6, 8), (5, 4), (4, 4)]):
                save('floor/%s%d' % (name, n + 1), [r[:8 * width] for r in im[at:at + height]])
                at += height
            save('whole/' + name, im)
        elif kind == 'furniture' or kind == 'map' and tone.ITEMS[i]['kind'] == 'bitmap':
            p = tone.picture(i)
            if name.startswith('bookcase'):
                im = books(p, name[-1] == '2')
            elif name.startswith('fireplace'):
                im = fire(p) if kind == 'furniture' else furniture(p, [(8, 16, 0, 24, 'fire'), (0, 60, 0, 48, 'slate')])
            else:
                im = furniture(p, FURNITURE[name])
            save(('furniture/' if kind == 'furniture' else 'pieces/') + name, im)


if __name__ == '__main__':
    main()
