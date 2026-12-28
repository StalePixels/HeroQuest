#!/usr/bin/env python3
"""Compares the pixels of the screens of two builds: usage screens.py BUILD BUILD

`screens.lua`, run with play.sh for each build first, writes them. The compiler takes
other ways with the options of the release, and a fault of it in the drawing changes no state.
"""
import os
import sys

HERE = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'build', 'screens')
a, b = (os.path.join(HERE, n.replace('/', '_')) for n in sys.argv[1:3])
names, bad = sorted(set(os.listdir(a)) | set(os.listdir(b))), 0
for n in names:
    x, y = (open(os.path.join(d, n), 'rb').read() if os.path.exists(os.path.join(d, n)) else b'' for d in (a, b))
    wrong = [k for k in range(max(len(x), len(y))) if x[k:k + 1] != y[k:k + 1]]
    if wrong:
        bad += 1
        print('%s: %d pixels, the first at %d,%d' % (n, len(wrong), wrong[0] % 256, wrong[0] // 256))
print('%d screens, %d differ' % (len(names), bad))
sys.exit(bad > 0 or not names)
