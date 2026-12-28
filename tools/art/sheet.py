#!/usr/bin/env python3
"""usage: sheet.py OUT.png COLUMNS SCALE BACKGROUND ID ...    painted pictures on one sheet, in build/. An id can be a pattern."""
import fnmatch
import glob
import os
import sys

from PIL import Image, ImageDraw

import palette

ART = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'art')
out, columns, scale, back = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), tuple(int(d) * 36 for d in sys.argv[4])
files = sorted(glob.glob(os.path.join(ART, '*', '*.png')))
ids = [f for a in sys.argv[5:] for f in files if fnmatch.fnmatch(os.path.relpath(f, ART)[:-4], a)]
ims = []
for f in ids:
    im = Image.open(f)
    mask = Image.frombytes('L', im.size, bytes(0 if v == palette.CLEAR else 255 for v in im.tobytes()))
    one = Image.new('RGB', im.size, back)
    one.paste(im.convert('RGB'), (0, 0), mask)
    ims.append(one.resize((im.width * scale, im.height * scale), 0))
w, h = max(i.width for i in ims) + 6, max(i.height for i in ims) + 14
s = Image.new('RGB', (w * columns, h * ((len(ims) + columns - 1) // columns)), back)
d = ImageDraw.Draw(s)
for n, i in enumerate(ims):
    s.paste(i, (n % columns * w, n // columns * h + 12))
    d.text((n % columns * w, n // columns * h), os.path.basename(ids[n])[:-4][-10:], fill=(255, 255, 255))
s.save(out)
print(len(ims), s.size)
