#!/usr/bin/env python3
"""Looks for parts of the original in a file, such as the NEX.

usage: clean.py FILE ...

It takes rows of bytes from all files of the disk, in many places, and searches for
them. A row that says nothing is left out: few different bytes, or numbers that count up.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map'))
import orig  # noqa: E402

LONG = 14


def main():
    bad, pieces = 0, {}
    for name, (_, size, _) in orig.FILES.items():
        data = orig.data(name)
        for at in range(0, size - LONG, 5):
            piece = data[at:at + LONG]
            steps = [b - a for a, b in zip(piece, piece[1:])]
            words = [piece[k] | piece[k + 1] << 8 for k in range(0, LONG - 1, 2)]
            other = [piece[k] | piece[k + 1] << 8 for k in range(1, LONG - 2, 2)]
            if any(len({(b - a) & 0xFFFF for a, b in zip(w, w[1:])}) == 1 for w in (words, other)):
                continue                # a table of multiples
            if len(set(piece)) > 5 and steps.count(1) < LONG // 2:
                pieces.setdefault(piece, (name, at))
    for path in sys.argv[1:]:
        with open(path, 'rb') as f:
            data = f.read()
        found = [(place, data.find(piece)) for piece, place in pieces.items() if piece in data]
        print('%s: %d pieces of the disk looked for, %d found' % (path, len(pieces), len(found)))
        for (name, at), where in found[:20]:
            print('  %s at %d is at %d' % (name, at, where))
        bad += len(found)
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
