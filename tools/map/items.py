#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the disk, with its place in the image.

The addresses are facts about the original (docs/map.md). A file of the disk is in
pieces, one for each part between two track heads of the image. The code is what
tools/map/dis.py reaches from the entries.
"""
import json
import os
import sys

sys.argv = sys.argv[:1]
import dis  # noqa: E402
import orig  # noqa: E402

OVER, OVER_AT, OVER_LENGTH = 0x5B00, 0xDB58, 0x11EE      # the menus: in SHOP, moved before they run
ENGINE_TABLES = [(0x6FD3, 0x6FD7), (0xA578, 0xA584), (0xA87C, 0xA888), (0xA926, 0xA932), (0x727A, 0x727B)]
HEROES = ['barbarian', 'dwarf', 'elf', 'wizard', 'ragnar']
WALLS = ['wall_left', 'wall_right', 'door_left_shut', 'door_left_open', 'door_right_shut', 'door_right_open',
         'arch_right_shut', 'arch_right_open', 'arch_left_shut', 'arch_left_open']
FURNITURE = ['table1', 'table2', 'rack1', 'rack2', 'bench1', 'bench2', 'bench3', 'spellbook', 'tomb', 'cupboard1', 'armoury1',
             'bookcase1', 'fireplace1', 'bookcase2', 'fireplace2', 'cupboard2', 'armoury2']
SCENES = {'MUSIC': [(0xE400, 'dead'), (0xE880, 'goblin'), (0xED00, 'shield'), (0xF180, 'elf'), (0xF600, 'dwarf'), (0xFA80, 'barbarian')],
          'LEV8': [(0xF382, 'skeleton'), (0xF802, 'fimir')], 'PICS': [(0xC440, 'wizard'), (0xC8C0, 'warrior')]}


def word(m, a):
    return m[a] | m[a + 1] << 8


def main():
    items = []

    def add(ident, kind, name, first, length, **more):
        base = orig.FILES[name][2]
        items.append(dict(id=ident, kind=kind, disk_file=name,
                          pieces=[dict(file=1, offset=o, length=n) for o, n in orig.pieces(name, first - base, length)],
                          address='0x%04X' % first, **more))

    def raw(ident, kind, offset, length):
        items.append(dict(id=ident, kind=kind, pieces=[dict(file=1, offset=offset, length=length)]))

    raw('disk/head', 'disk', 0, 256)
    for t in range(orig.disk[0x30]):
        if not orig.disk[0x34 + t]:
            continue        # not formatted
        raw('disk/track%02d' % t, 'disk', 256 + t * 4864, 256)
    raw('disk/directory', 'disk', orig.place(orig.START), 2048)
    for name, (block, _, _) in orig.FILES.items():
        raw('disk/%s_head' % name.lower(), 'disk', orig.place(orig.START + block * 1024), 128)
    add('loading/screen', 'screen', 'SCREEN', 0x4000, 6912)
    add('disk/loader', 'basic', 'DISK', 0, 93)

    game, shop = orig.memory('GAME'), orig.memory('SHOP')

    def code(prefix, name, mem, first, last, entries, tables=(), shift=0, grow=True):
        dis.MEM[:] = mem
        entries = list(entries)
        while True:
            found, _ = dis.trace(entries, first, last)
            used = bytearray(65536)
            for pc, (n, _) in found.items():
                used[pc:pc + n] = b'\1' * n
            for a, b in tables:
                used[a:b] = b'\1' * (b - a)
            new = [a for a in range(first, last) if not used[a] and (a == first or used[a - 1])]
            if not grow or not new:
                break
            entries += new
        used = bytearray(65536)
        for pc, (n, _) in found.items():
            used[pc:min(pc + n, last)] = b'\1' * (min(pc + n, last) - pc)
        a = first
        while a < last:
            if used[a]:
                b = a
                while b < last and used[b]:
                    b += 1
                add('%s/code_%04x' % (prefix, a), 'code', name, a + shift, b - a, **({'runs_at': '0x%04X' % a} if shift else {}))
                a = b
            a += 1

    # GAME
    add('loader/code', 'code', 'GAME', 0x6400, 0x0338)
    add('loader/names', 'bytes', 'GAME', 0x672F + 9, 0x6771 - 0x6738)
    add('loader/unused', 'bytes', 'GAME', 0x6771, 0x6D7E - 0x6771, note='an old tape loader and zeros; no code uses it')
    code('engine', 'GAME', game, 0x6D7E, 0xA987, [0x6D7E, 0x6F96] + [word(game, a) for t in ENGINE_TABLES[1:4] for a in range(*t, 2)],
         ENGINE_TABLES)
    for a, b in ENGINE_TABLES:
        add('engine/table_%04x' % a, 'bytes', 'GAME', a, b - a)
    add('state/variables', 'bytes', 'GAME', 0xA987, 0xA9EB - 0xA987)
    for n, h in enumerate(HEROES):
        add('heroes/' + h, 'bytes', 'GAME', 0xA9EB + 26 * n, 26)
    add('state/pointer', 'bytes', 'GAME', 0xAA6D, 0xAA7F - 0xAA6D)
    add('texts/dice', 'bytes', 'GAME', 0xAA7F, 0xAA92 - 0xAA7F)
    add('monsters/kinds', 'bytes', 'GAME', 0xAA92, 100)
    add('data/screen_rows', 'bytes', 'GAME', 0xAAF6, 352)
    add('texts/boxes1', 'bytes', 'GAME', 0xAC56, 0xB1E2 - 0xAC56)
    add('texts/panel', 'bytes', 'GAME', 0xB1E2, 0xB24B - 0xB1E2)
    add('map/tiles', 'chars', 'GAME', 0xB24B, 0xB34B - 0xB24B, count=32)
    add('font/fancy', 'chars', 'GAME', 0xB34B, 0x220, count=68)
    add('data/icons', 'bytes', 'GAME', 0xB56B, 0xB5B8 - 0xB56B)
    add('texts/names', 'bytes', 'GAME', 0xB5B8, 0xB713 - 0xB5B8)
    add('data/gold', 'bytes', 'GAME', 0xB713, 0xB737 - 0xB713)
    add('data/view', 'bytes', 'GAME', 0xB737, 0xB7B6 - 0xB737)
    add('data/walls', 'bytes', 'GAME', 0xB7B6, 0xB816 - 0xB7B6)
    add('texts/lists', 'bytes', 'GAME', 0xB816, 0xC1AE - 0xB816)
    add('data/walks', 'bytes', 'GAME', 0xC1AE, 0xC232 - 0xC1AE)
    add('data/frames', 'frames', 'GAME', 0xC232, 66 * 4)
    add('data/cells', 'bytes', 'GAME', 0xC33A, 0xC474 - 0xC33A)
    add('data/rooms', 'bytes', 'GAME', 0xC474, 43 * 4)
    add('data/paper', 'bytes', 'GAME', 0xC520, 51)
    add('pointer/arrow', 'bitmap', 'GAME', 0xC553, 48, width_bytes=3, height=16)
    add('pointer/mask', 'bitmap', 'GAME', 0xC583, 60, width_bytes=3, height=20)
    for n, w in enumerate(WALLS):
        add('walls/' + w, 'bitmap', 'GAME', 0xC5BF + 150 * n, 150, width_bytes=3, height=50)
    seen = {}
    for n in range(64):
        a, h = word(game, 0xC234 + 4 * n), game[0xC233 + 4 * n]
        if a not in seen:
            seen[a] = 1
            add('figures/frame%02d' % n, 'bitmap', 'GAME', a, 3 * h, width_bytes=3, height=h)
    add('things/throne', 'bitmap', 'GAME', 0xE42B, 62, width_bytes=2, height=31)
    add('things/chest', 'bitmap', 'GAME', 0xE469, 63, width_bytes=3, height=21)
    for a, n in [(0xE4A8, 'plain'), (0xE520, 'stairs2'), (0xE598, 'stairs1'), (0xE610, 'stairs3'), (0xE688, 'stairs4'), (0xFF01, 'pit'),
                 (0xFF79, 'blocked')]:
        add('floor/' + n, 'diamond', 'GAME', a, 120)
    add('state/screen', 'bytes', 'GAME', 0xE700, 0xFD60 - 0xE700, note='work memory: the picture that is drawn; the bytes on the disk are left over')
    code('keys', 'GAME', game, 0xFD60, 0xFDEB, [0xFD60, 0xFD90, 0xFDB8, 0xFDE0])
    add('state/top', 'bytes', 'GAME', 0xFDEB, 0xFF01 - 0xFDEB)
    add('state/last', 'bytes', 'GAME', 0xFFF1, 13)

    # SHOP
    add('frame/screen', 'screen', 'SHOP', 0xC000, 6912)
    add('frame/unused', 'bytes', 'SHOP', 0xDB00, 0x58)
    m = bytearray(65536)
    m[OVER:OVER + OVER_LENGTH] = shop[OVER_AT:OVER_AT + OVER_LENGTH]
    code('menu', 'SHOP', m, OVER, 0x6680, [0x5B00, 0x5B3F], shift=OVER_AT - OVER, grow=False)
    add('menu/data', 'bytes', 'SHOP', 0x6680 - OVER + OVER_AT, 0xED00 - (0x6680 - OVER + OVER_AT), runs_at='0x6680')
    furniture = {}
    for n, name in enumerate(FURNITURE):
        a = 0x88C8 + 6 * n
        w, h, at = game[a] + 1, game[a + 1], word(game, a + 4)
        furniture[at] = (name, w, h)
        add('furniture/' + name, 'bitmap', 'SHOP', at, w * h, width_bytes=w, height=h, map_value=0x4B + n)
        t = 0x9498 + 8 * n
        add('map/%s' % name, 'bitmap', 'SHOP', word(game, t + 2), word(game, t + 4), width_bytes=game[t + 6], height=game[t + 7])
    # MUSIC
    music = orig.memory('MUSIC')
    code('player', 'MUSIC', music, 0xC000, 0xE268, [0xD388], grow=False)
    add('sound/songs', 'bytes', 'MUSIC', 0xC000, 0x1388)
    add('sound/notes', 'bytes', 'MUSIC', 0xDC08, 0xDD88 - 0xDC08)
    add('sound/state', 'bytes', 'MUSIC', 0xDD88, 0xDE9E - 0xDD88)
    add('sound/effects_state', 'bytes', 'MUSIC', 0xE268, 0xE400 - 0xE268)
    for name, scenes in SCENES.items():
        for a, s in scenes:
            add('scenes/' + s, 'bitmap', name, a, 1024, width_bytes=16, height=64)
            if a + 1152 <= orig.FILES[name][2] + orig.FILES[name][1]:
                add('scenes/%s_colours' % s, 'bytes', name, a + 1024, 128)
    add('font/fancy_again', 'chars', 'PICS', 0xC000, 0x220, count=68)
    add('font/plain', 'chars', 'PICS', 0xC220, 0x220, count=68)
    # the quests
    for q in range(14):
        name = 'LEV1' if q < 7 else 'LEV8'
        mem = orig.memory(name)
        at = word(shop, 0x66E6 + 2 * q - OVER + OVER_AT)
        p = 'quest%02d/' % (q + 1)
        add(p + 'rooms', 'grid', name, at, 512)
        add(p + 'walls', 'grid', name, at + 512, 512)
        add(p + 'starts', 'bytes', name, at + 1024, 12)
        add(p + 'finds', 'bytes', name, at + 1036, 86)
        head = at + 1122
        h = [word(mem, head + 2 * i) for i in range(5)]
        add(p + 'head', 'bytes', name, head, 12)
        add(p + 'briefing', 'text', name, head + h[0], h[1])
        add(p + 'monsters', 'monsters', name, head + h[2], h[3])
        add(p + 'contents', 'contents', name, head + h[4], 3 * mem[head + 10])
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')


if __name__ == '__main__':
    main()
