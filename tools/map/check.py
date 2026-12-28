#!/usr/bin/env python3
"""Decodes every item of map.json, and lists the bytes of the disk that no item has.

It writes pictures and texts to build/map/. It stops when an item is outside the
image, when two items share bytes that are not both a table and its content, when
a number in a table leads to nothing, or when a text does not end where it should.
The output holds parts of the original.
"""
import json
import os
import sys

from PIL import Image

import orig

OUT = orig.OUT


def fail(item, what):
    sys.exit('%s: %s' % (item['id'], what))


def bitmap(d, width, height):
    im = Image.new('L', (width * 8, height))
    im.putdata([255 * (d[y * width + (x >> 3)] >> (7 - (x & 7)) & 1) for y in range(height) for x in range(width * 8)])
    return im


def diamond(d):
    """A floor cell: 24 rows of 4, 5 or 6 bytes, all from the left."""
    im, at = Image.new('L', (48, 24)), 0
    for y in range(24):
        width = (4, 5, 6, 6, 5, 4)[y >> 2]
        im.paste(bitmap(d[at:at + width], width, 1), ((6 - width) * 4 // 8 * 8, y))
        at += width
    assert at == 120
    return im


def screen(d):
    im = Image.new('RGB', (256, 192))
    for y in range(192):
        for x in range(256):
            b = d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
            a = d[6144 + (y >> 3) * 32 + (x >> 3)]
            c, v = (a & 7 if b else a >> 3 & 7), 255 if a & 64 else 205
            im.putpixel((x, y), ((c >> 1 & 1) * v, (c >> 2 & 1) * v, (c & 1) * v))
    return im


def text(item, d):
    """A script of the text routine: colours, places and characters."""
    out, at = '', 0
    while at < len(d):
        c = d[at]
        if c == 0xFA:
            return out, at + 1
        if c == 0xFF:
            o = d[at + 1] | d[at + 2] << 8
            out, at = out + '\n%d,%d: ' % (o & 31, o >> 5), at + 3
        elif c == 0xFB:
            out, at = out + '{%02x}' % d[at + 1], at + 2
        elif 0x30 <= c < 0x74:
            out, at = out + (' ' if c == 0x5F else chr(c) if c < 0x5B else '<%02x>' % c), at + 1
        else:
            fail(item, 'has the byte %02x' % c)
    fail(item, 'has no end')


def main():
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map.json')) as f:
        items = json.load(f)
    os.makedirs(OUT, exist_ok=True)
    owner, data = [None] * len(orig.disk), {}
    for i in items:
        d = b''
        for p in i['pieces']:
            a, n = p['offset'], p['length']
            if a < 0 or n < 1 or a + n > len(orig.disk):
                fail(i, 'is outside the image')
            d += orig.disk[a:a + n]
            for k in range(a, a + n):
                if owner[k]:
                    fail(i, 'has bytes of ' + owner[k])
                owner[k] = i['id']
        data[i['id']] = d
    figures = {i['address']: i for i in items if i['id'].startswith(('figures/', 'things/'))}
    for i in items:
        d, name = data[i['id']], os.path.join(OUT, i['id'].replace('/', '_'))
        group = i['id'].split('/')[0]
        if i['kind'] == 'screen':
            screen(d).save(name + '.png')
        elif i['kind'] == 'bitmap':
            if len(d) != i['width_bytes'] * i['height']:
                fail(i, 'has another size')
            bitmap(d, i['width_bytes'], i['height']).save(name + '.png')
        elif i['kind'] == 'diamond':
            diamond(d).save(name + '.png')
        elif i['kind'] == 'chars':
            im = Image.new('L', (128, 8 * ((i['count'] + 15) // 16)))
            for n in range(i['count']):
                im.paste(bitmap(d[8 * n:8 * n + 8], 1, 8), (n % 16 * 8, n // 16 * 8))
            im.save(name + '.png')
        elif i['kind'] == 'frames':
            for n in range(66):
                f = figures.get('0x%04X' % (d[4 * n + 2] | d[4 * n + 3] << 8))
                if not f or f['width_bytes'] != d[4 * n] >> 3 or f['height'] != d[4 * n + 1]:
                    fail(i, 'has no picture for frame %d' % n)
        elif i['kind'] == 'grid' and i['id'].endswith('/rooms'):
            if any(v > 42 for v in d[:494]):
                fail(i, 'has a room that is not there')
        elif i['kind'] == 'text':
            t, end = text(i, d)
            if end != len(d):
                fail(i, 'ends %d bytes early' % (len(d) - end))
            with open(name + '.txt', 'w') as f:
                f.write(t + '\n')
        elif i['kind'] == 'monsters':
            for n in range(0, len(d), 10):
                if d[n] and (d[n + 1] > 25 or d[n + 2] > 18 or d[n + 8] > 12 or d[n + 9] > 19):
                    fail(i, 'has a bad monster %d' % (n // 10))
        elif i['kind'] == 'contents':
            for n in range(0, len(d), 3):
                if d[n] > 25 or d[n + 1] > 18 or not 0x30 <= d[n + 2] <= 0x5B:
                    fail(i, 'has a bad thing %d' % (n // 3))
        elif i['id'].endswith('/starts'):
            rooms = data[group + '/rooms']
            if any(d[n] > 25 or d[n + 1] > 18 for n in range(0, 12, 3)):
                fail(i, 'is outside the map')
    print(len(items), 'items, no errors')
    at = 0
    while at < len(owner):
        if owner[at] is None:
            end = at
            while end < len(owner) and owner[end] is None:
                end += 1
            d = orig.disk[at:end]
            print('%6d:%-5d in no item%s' % (at, end - at, ', all %02x' % d[0] if len(set(d)) == 1 else ' ' + d[:16].hex()))
            at = end
        at += 1


if __name__ == '__main__':
    main()
