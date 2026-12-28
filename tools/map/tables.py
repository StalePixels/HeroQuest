#!/usr/bin/env python3
"""Writes gfx/pictures.json from map.json: the regions of the disk in RAM, and the pictures.

docs/map.md says what they are. A floor cell has rows of three widths, so it is in five
strips here, and the program puts them together. It stops when an item is not at
the place that its region gives it.
"""
import json
import os

import orig

HERE = os.path.dirname(os.path.abspath(__file__))
# name: (file, first page). src/game.h has the page plan.
REGIONS = {'game': ('GAME', 50), 'shop': ('SHOP', 56), 'music': ('MUSIC', 58), 'pics': ('PICS', 60), 'lev1': ('LEV1', 61), 'lev8': ('LEV8', 63)}
# name: (region, page, pages, kinds of picture). The frame comes last: it takes the place of the region game.
GROUPS = [('figures', 'game', 65, 8, ['figures', 'pointer']), ('room', 'game', 73, 3, ['walls', 'things', 'floor']), ('plan', 'game', 91, 1, ['plan']),
          ('furniture', 'shop', 76, 5, ['furniture']), ('pieces', 'shop', 92, 1, ['pieces']), ('frame', 'shop', 50, 6, ['frame']),
          ('scenes', 'music', 81, 6, ['scene']), ('scenes8', 'lev8', 87, 2, ['scene8']), ('scenes7', 'pics', 89, 2, ['scene7']),
          ('quests1', 'lev1', 61, 0, []), ('quests8', 'lev8', 63, 0, [])]
FROM = {'figures': 'figures', 'walls': 'walls', 'things': 'things', 'furniture': 'furniture', 'map': 'pieces'}
STRIPS = [(4, 4), (5, 4), (6, 8), (5, 4), (4, 4)]               # bytes, rows


def main():
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    pictures = []

    def add(ident, region, item, at, width, height, sets, **more):
        name, _ = REGIONS[region]
        base = orig.FILES[name][2]
        first = int(item['address'], 16) + at
        assert item['disk_file'] == name and orig.pieces(name, first - base, 1)[0][0] in range(1, len(orig.disk)), item['id']
        pictures.append(dict(id=ident, region=region, address='0x%04X' % first, kind=more.pop('kind', 'bitmap'), **(dict(width_bytes=width, height=height) if width else {}),
                             sets=sets, **more))

    for i in items:
        group, name = i['id'].split('/')
        if i['kind'] == 'bitmap' and group in FROM:
            region = 'shop' if i['disk_file'] == 'SHOP' else 'game'
            add(FROM[group] + '/' + name, region, i, 0, i['width_bytes'], i['height'], ['common', 'room'] if group == 'walls' else ['common'])
        elif i['id'] == 'pointer/arrow':
            add('pointer/arrow', 'game', i, 0, 3, 8, ['common'])
        elif i['kind'] == 'diamond':
            at = 0
            for n, (w, h) in enumerate(STRIPS):
                add('floor/%s%d' % (name, n + 1), 'game', i, at, w, h, ['room'])
                at += w * h
        elif i['id'] == 'map/tiles':
            add('plan/tiles', 'game', i, 0, 1, 8, ['common'], kind='font', count=i['count'])
        elif i['id'] == 'frame/screen':
            add('frame/screen', 'shop', i, 0, None, None, ['common', 'room'], kind='screen')
        elif group == 'scenes' and i['kind'] == 'bitmap':
            region, to = {'MUSIC': ('music', 'scene'), 'LEV8': ('lev8', 'scene8'), 'PICS': ('pics', 'scene7')}[i['disk_file']]
            add(to + '/' + name, region, i, 0, 16, 64, ['common'])
    out = {
        'regions': [dict(name=n, page=p, first='0x%04X' % orig.FILES[f][2],
                         pieces=[dict(file=1, offset=o, length=k) for o, k in orig.pieces(f)]) for n, (f, p) in REGIONS.items()],
        'groups': [dict(name=n, region=r, page=p, pages=k, pictures=q) for n, r, p, k, q in GROUPS],
        'sets': [dict(name='common', first=0, count=128), dict(name='room', first=128, count=64)],
        'pictures': pictures,
        'data': []}
    with open(os.path.join(HERE, '..', '..', 'gfx', 'pictures.json'), 'w') as f:
        json.dump(out, f, indent=1)
        f.write('\n')
    print(len(pictures), 'pictures')


if __name__ == '__main__':
    main()
