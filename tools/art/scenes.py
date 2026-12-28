#!/usr/bin/env python3
"""Paints the ten scenes, the frame, the tiles of the map and the loading screen.

Here a set bit is light. The colours of the original's cells say what most places
are. Where a cell has two things, a polygon says which is which: the first one that
has a place counts, then the table of the scene for the 8 colours.
"""
import palette
import tone
from figures import save

S = palette.shade
BLACK, BLUE, RED, MAGENTA, GREEN, CYAN, YELLOW, WHITE = range(8)


def within(x, y, poly):
    """Is the middle of a pixel in a polygon?"""
    x, y, hit = x + .5, y + .5, False
    for (ax, ay), (bx, by) in zip(poly, poly[1:] + poly[:1]):
        if (ay > y) != (by > y) and x < (bx - ax) * (y - ay) / (by - ay) + ax:
            hit = not hit
    return hit


def box(a, b, c, d):
    return [(a, b), (c, b), (c, d), (a, d)]


SCENES = {
    'dead': ([(box(84, 36, 128, 64), 'bone'), (box(0, 46, 40, 64), 'bone'), ([(40, 6), (62, 0), (84, 8), (90, 40), (84, 64), (48, 64), (44, 30)], 'orc')],
             {MAGENTA: 'slate', RED: 'slate', BLUE: 'slate', WHITE: 'bone'}),
    'goblin': ([([(60, 6), (92, 6), (104, 0), (104, 30), (92, 34), (88, 64), (62, 64)], 'orc'), (box(0, 40, 34, 64), 'orc'), (box(94, 32, 128, 64), 'cloth'),
                ([(30, 2), (62, 2), (62, 64), (44, 64), (44, 30)], 'orc'), (box(14, 14, 46, 54), 'steel')],
               {MAGENTA: 'slate', RED: 'wood', WHITE: 'steel', GREEN: 'orc', YELLOW: 'gold'}),
    'shield': ([([(0, 50), (60, 18), (74, 16), (72, 28), (12, 60), (0, 64)], 'steel')],
               {BLUE: 'blue', RED: 'wood', MAGENTA: 'purple', WHITE: 'steel'}),
    'elf': ([([(58, 0), (96, 0), (98, 30), (86, 20), (84, 14), (72, 18), (70, 32), (44, 26)], 'gold'), (box(56, 14, 94, 62), 'skin'), (box(28, 34, 58, 58), 'skin')],
            {MAGENTA: 'slate', GREEN: 'green', YELLOW: 'skin', CYAN: 'gold', BLUE: 'blue', RED: 'red', WHITE: 'gold'}),
    'dwarf': ([([(54, 0), (128, 0), (128, 31), (96, 28), (66, 14)], 'steel'), ([(8, 10), (30, 10), (44, 18), (40, 38), (10, 40)], 'skin'), (box(8, 32, 70, 60), 'beard'), (box(26, 2, 56, 24), 'beard')],
              {BLUE: 'slate', YELLOW: 'skin', WHITE: 'beard', CYAN: 'steel', RED: 'red', MAGENTA: 'wood'}),
    'barbarian': ([([(56, 14), (84, 14), (84, 50), (70, 60), (56, 46)], 'skin'), ([(36, 4), (56, 0), (86, 0), (102, 8), (102, 60), (84, 60), (84, 14), (56, 14), (52, 60), (36, 60)], 'beard')],
                  {BLUE: 'slate', CYAN: 'beard', WHITE: 'beard', MAGENTA: 'skin', RED: 'fire'}),
    'skeleton': ([([(24, 8), (60, 4), (84, 16), (70, 42), (30, 42)], 'bone'), (box(96, 4, 128, 62), 'steel')],
                 {RED: 'red', CYAN: 'steel', YELLOW: 'bone', WHITE: 'bone', MAGENTA: 'purple'}),
    'fimir': ([([(66, 28), (78, 28), (80, 40), (66, 40)], 'red')],
              {GREEN: 'green', MAGENTA: 'slate', RED: 'red', WHITE: 'bone', BLUE: 'slate', YELLOW: 'gold'}),
    'wizard': ([([(74, 4), (90, 4), (92, 16), (78, 24)], 'skin'), (box(56, 16, 98, 34), 'skin')],
               {MAGENTA: 'slate', WHITE: 'steel', CYAN: 'cyan', YELLOW: 'gold', RED: 'red', BLUE: 'blue'}),
    'warrior': ([([(60, 30), (100, 30), (98, 62), (62, 62)], 'cyan')],
                {MAGENTA: 'purple', BLUE: 'steel', RED: 'red', CYAN: 'cyan'}),
}


def light(p, cells, wide, places, table, gain=6.8, base=.3):
    h, w = len(p), len(p[0])
    t = tone.tones(p)
    im = []
    for y in range(h):
        row = []
        for x in range(w):
            ramp = next((r for poly, r in places if within(x, y, poly)), None)
            c = cells[y // 8 * wide + x // 8] & 7
            ramp = ramp or table.get(c, 'grey')
            level = base + gain * t[y][x]
            row.append(0 if t[y][x] < .04 else S(ramp, level))
        im.append(row)
    return im


# --- the frame: Morcar above, bones below, and the icons ----------------------------------

FRAME = [([(192, 0), (240, 0), (246, 22), (222, 50), (204, 48), (188, 28)], 'skin'),
         (box(0, 128, 14, 192), 'slate'), ([(14, 134), (100, 150), (110, 192), (14, 192)], 'bone'),
         (box(74, 176, 96, 192), 'gold'), (box(0, 0, 80, 60), 'red'), (box(80, 0, 256, 90), 'grey')]
ICONS = [(box(176, 176, 207, 192), 'gold'), (box(208, 160, 224, 178), 'cyan'), (box(208, 178, 232, 192), 'gold'), (box(224, 148, 256, 168), 'steel'),
         (box(232, 168, 256, 192), 'bone'), (box(160, 184, 176, 192), 'gold')]


def room_cells():
    """From the table at 0xC520: for each row of cells, the first one and how many follow."""
    d = tone.data('data/paper')
    out = [[False] * 32 for _ in range(24)]
    for n in range(17):
        a, k = (d[3 * n] | d[3 * n + 1] << 8) - 0x5800, d[3 * n + 2]
        for i in range(a, a + k + 1):
            out[i // 32][i % 32] = True
    return out


ROOM = room_cells()


def frame():
    bits, cells = tone.screen(tone.data('frame/screen'))
    # the rough edge of the room gives no light to the pictures beside it
    t = tone.tones([[0 if ROOM[y // 8][x // 8] else bits[y][x] for x in range(256)] for y in range(192)])
    im = []
    for y in range(192):
        row = []
        for x in range(256):
            if ROOM[y // 8][x // 8]:            # ink is the rough edge, and paper is the dark of the room
                near = any(0 <= y + b < 192 and 0 <= x + a < 256 and ROOM[(y + b) // 8][(x + a) // 8] and not bits[y + b][x + a]
                           for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                row.append(S('slate', 3.2) if bits[y][x] and near else S('slate', 1.2) if bits[y][x] else S('dark', 4))
                continue
            ramp = next((r for poly, r in ICONS if within(x, y, poly)), None) or next((r for poly, r in FRAME if r and within(x, y, poly)), 'slate')
            v = t[y][x]
            row.append(0 if v < .04 else S(ramp, .3 + 6.6 * v))
        im.append(row)
    return im


# --- the tiles of the map: lines, then signs -------------------------------------------------

def tiles():
    rows = tone.rows(tone.data('map/tiles'), 1, 256)
    signs = {12: 'red', 13: 'wood', 14: 'wood', 15: 'gold', 16: 'slate', 17: 'slate', 18: 'gold', 19: 'wood', 20: 'red', 21: 'green', 22: 'green', 23: 'red', 24: 'grey',
             25: 'blue', 26: 'wood', 27: 'purple', 28: 'red', 29: 'blue', 30: 'green', 31: 'purple'}
    im = []
    for y, r in enumerate(rows):
        n, row = y // 8, []
        for v in r:
            row.append((S(signs[n], 2.2) if n in signs else S('wood', 1)) if v else palette.CLEAR)
        im.append(row)
    return im


# --- the loading screen has a palette of its own; the ramps are enough for it ------------------

def loading():
    bits, cells = tone.screen(tone.data('loading/screen'))
    t = tone.tones(bits)
    im = []
    for y in range(192):
        row = []
        for x in range(256):
            c = cells[y // 8 * 32 + x // 8]
            ink, paper = c & 7, c >> 3 & 7
            v = t[y][x]
            if paper and ink == 0:              # dark on a colour
                v, ink = 1 - v, paper
            elif paper and ink:
                v = 1 - v if paper > ink else v
                ink = max(ink, paper)
            ramp = {RED: 'red', YELLOW: 'gold', GREEN: 'green', CYAN: 'cyan', WHITE: 'bone', BLUE: 'blue', MAGENTA: 'purple', BLACK: 'grey'}[ink]
            level = .2 + 6.4 * v
            if ink == RED:
                level *= .72                    # the skulls stay behind the letters
            if ink == YELLOW and v > .6:
                level = 7.2 - abs(y - 74) * .09     # the letters shine in the middle
            if ink == WHITE:                    # letters: no tone in them
                v = bits[y][x]
                level = 6.6 - .35 * (y & 7)
            row.append(0 if v < .04 else S(ramp, level))
        im.append(row)
    return im


def main():
    for i in [i for i in tone.ITEMS if i.startswith('scenes/') and not i.endswith('_colours')]:
        name = i.split('/')[1]
        places, table = SCENES[name]
        cells = tone.data(i + '_colours') if i + '_colours' in tone.ITEMS else bytes(128)
        to = {'skeleton': 'scene8/', 'fimir': 'scene8/', 'wizard': 'scene7/', 'warrior': 'scene7/'}.get(name, 'scene/')
        save(to + name, light(tone.picture(i), cells, 16, places, table))
    save('frame/screen', frame())
    save('plan/tiles', tiles())
    save('loading/screen', loading())


if __name__ == '__main__':
    main()
