"""The colours: 0 to 127 are the set `common`, 128 to 191 the set `room`.

A ramp is 8 indexes from dark to light. A colour is three digits from 0 to 7: red,
green and blue, as the Next has them. src/text.c and src/view/ use some of these numbers.
"""
RAMPS = {
    'grey':    (0,   '000 111 222 333 444 555 666 777'),
    'slate':   (8,   '001 112 223 334 445 556 667 777'),
    'wood':    (16,  '100 210 310 420 531 641 752 764'),
    'gold':    (24,  '210 320 430 541 651 761 773 776'),
    'red':     (32,  '100 200 311 411 511 622 733 755'),
    'green':   (40,  '010 120 030 131 241 352 463 675'),
    'blue':    (48,  '001 012 023 124 235 346 457 667'),
    'purple':  (56,  '101 202 213 314 425 536 647 767'),
    'cyan':    (64,  '011 022 133 144 255 356 467 677'),
    'skin':    (72,  '210 311 421 532 643 654 765 776'),
    'bone':    (80,  '211 322 432 543 654 765 776 777'),
    'orc':     (88,  '010 120 230 341 452 562 673 775'),
    'fire':    (96,  '200 410 520 630 740 751 763 775'),
    'steel':   (104, '011 122 233 344 455 566 677 777'),
    'beard':   (112, '200 310 420 530 641 752 763 775'),
    'cloth':   (120, '110 220 331 442 553 664 775 776'),
    # the set `room`. The first 48 get the tint of the room (src/view/room.c)
    'wall':    (128, '000 111 222 333 444 555 666 777'),
    'floor':   (136, '000 111 222 222 333 444 555 666'),
    'joint':   (144, '000 000 111 111 222 222 333 333'),
    'arch':    (152, '000 111 222 333 444 555 666 777'),
    'dark':    (160, '000 000 000 111 111 111 222 222'),
    'spare':   (168, '000 111 222 333 444 555 666 777'),
    'door':    (176, '100 210 310 421 531 642 753 764'),
    'iron':    (184, '000 111 122 233 344 455 566 677'),
}
CLEAR = 227


def colours():
    """768 numbers for a PNG. The indexes that no set has are grey."""
    out = [(0, 0, 0)] * 256
    for first, ramp in RAMPS.values():
        for n, c in enumerate(ramp.split()):
            out[first + n] = tuple(int(d) for d in c)
    out[CLEAR] = (7, 0, 7)
    return [round(v * 255 / 7) for c in out for v in c]


def shade(ramp, level):
    """Level 0 to 7 of a ramp, rounded and held inside it."""
    return RAMPS[ramp][0] + max(0, min(7, int(level + .5)))
