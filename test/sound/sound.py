#!/usr/bin/env python3
"""Compares src/tune.c with the original's player, by the AY registers of each frame.

usage: sound.py [FRAMES]     TICKS names z88dk-ticks

The original runs in z88dk-ticks, with each OUT to the AY as a write to a table.
Songs 0 to 2 are compared by all registers, and the nine sounds by those of the
third channel, one after the other, in an order where each follows another one.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402

OUT = os.path.join(ROOT, 'build', 'test')
TICKS = os.environ.get('TICKS', 'z88dk-ticks')
REGS, LOG, DRIVER = 0x2000, 0x2100, 0x8000


def original(song, sound, frames):
    """The registers after each frame. The log takes 11 bytes for each, so it goes in parts."""
    m = orig.memory('MUSIC')
    # OUT (C),reg with BC = FFFD, LD B,BF, OUT (C),value: it is always these 6 bytes
    n = 0
    a = 0xD388
    while a < 0xE268:
        if m[a] == 0x01 and m[a + 1] == 0xFD and m[a + 2] == 0xFF:          # ld bc,fffd; out (c),h; ld b,bf; out (c),a
            assert bytes(m[a + 3:a + 9]) == bytes([0xED, 0x61, 0x06, 0xBF, 0xED, 0x79]), hex(a)
            m[a:a + 9] = bytes([0x06, REGS >> 8, 0x4C, 0x02, 0, 0, 0, 0, 0])        # ld b,20; ld c,h; ld (bc),a
            n += 1
            a += 8
        a += 1
    assert n == 6, n
    per = 2000
    result = b''
    code = [0xF3, 0x31, 0, 0xBF, 0x16, song, 0x3E, 2, 0xCD, 0x88, 0xD3]
    done = 0
    while done < frames:
        now = min(per, frames - done)
        c = code if not done else [0xF3, 0x31, 0, 0xBF]
        m[LOG:LOG + 0x100] = bytes(0x100)
        # hl': the log, bc': frames left; at 0x1FF0 the frame, 0x1FF2 the next sound's countdown
        c = c + [0x21, LOG + 0x100 & 255, LOG + 0x100 >> 8, 0x22, 0xF4, 0x1F, 0x21, now & 255, now >> 8, 0x22, 0xF0, 0x1F]
        loop = DRIVER + len(c)
        c += [0x3A, 0xF2, 0x1F, 0x3D, 0x32, 0xF2, 0x1F, 0x20, 18,           # the sound, when its countdown is 0
              0x3E, 100, 0x32, 0xF2, 0x1F, 0x21, 0xF3, 0x1F, 0x5E, 0x7E, 0x3C, 0xFE, 9, 0x38, 1, 0xAF, 0x77]
        c += [0xCD, 0xC0, 0x80]                                             # starts it, when there are sounds
        skip = len(c) - (loop - DRIVER) - 9
        c[loop - DRIVER + 8] = skip
        c += [0xAF, 0xCD, 0x88, 0xD3, 0x3E, 1, 0xCD, 0x88, 0xD3]
        c += [0xED, 0x5B, 0xF4, 0x1F, 0x21, 0, REGS >> 8, 0x01, 11, 0, 0xED, 0xB0, 0xED, 0x53, 0xF4, 0x1F]
        c += [0x2A, 0xF0, 0x1F, 0x2B, 0x22, 0xF0, 0x1F, 0x7C, 0xB5, 0xC2, loop & 255, loop >> 8, 0xC3, 0xF0, 0x80]
        m[DRIVER:DRIVER + len(c)] = bytes(c)
        assert len(c) < 0xC0
        m[0x80C0:0x80C6] = bytes([0x3E, 4, 0xC3, 0x88, 0xD3, 0]) if sound >= 0 else bytes([0xC9] * 6)
        if not done:
            m[0x1FF2], m[0x1FF3] = 3, max(sound, 0)
        with tempfile.TemporaryDirectory() as t:
            a, b = os.path.join(t, 'a.bin'), os.path.join(t, 'b.bin')
            with open(a, 'wb') as f:
                f.write(m)
            r = subprocess.run([TICKS, '-mz80', '-pc', '%04x' % DRIVER, '-end', '80f0', '-counter', '900000000', '-output', b, a], capture_output=True, text=True, timeout=100)
            if not os.path.exists(b):
                sys.exit('ticks: %d %s %s' % (r.returncode, r.stdout[-500:], r.stderr[-500:]))
            with open(b, 'rb') as f:
                m = bytearray(f.read()[:65536])
        assert m[0x1FF0] == m[0x1FF1] == 0, 'the original does not come back'
        result += m[LOG + 0x100:LOG + 0x100 + 11 * now]
        done += now
    return result


def main():
    frames = int(sys.argv[1]) if sys.argv[1:] else 6000
    os.makedirs(OUT, exist_ok=True)
    host = os.path.join(OUT, 'tune')
    subprocess.run(['cc', '-O1', '-Wall', '-Wextra', '-DHOST', '-o', host, os.path.join(ROOT, 'test', 'sound', 'host.c'),
                    os.path.join(ROOT, 'src', 'tune.c')], check=True)
    data = os.path.join(OUT, 'music.bin')
    with open(data, 'wb') as f:
        f.write(orig.data('MUSIC'))
    bad = 0
    for song, sound in ((0, -1), (1, -1), (2, -1), (0, 0), (0, 5)):
        n = frames if sound < 0 else 1800
        a = original(song, sound, n)
        b = subprocess.run([host, data, str(song), str(sound), str(n)], capture_output=True, check=True).stdout
        name = 'song %d' % song if sound < 0 else 'sounds from %d' % sound
        wrong = 0
        for i in range(n):
            x, y = a[11 * i:11 * i + 11], b[22 * i:22 * i + 11] if sound < 0 else b[22 * i + 11:22 * i + 22]
            if sound >= 0:
                x, y = (bytes([r[4] if not r[7] & 4 else 0, r[5] if not r[7] & 4 else 0, r[6] if not r[7] & 0x20 else 0, r[7] & 0x24, r[10] if r[7] & 0x24 != 0x24 else 0]) for r in (x, y))
                if not x[4] and not y[4]:
                    continue            # it is not to be heard
            if x != y:
                wrong += 1
                if wrong <= 4:
                    print('%s, frame %d: %s is %s' % (name, i, x.hex(' '), y.hex(' ')))
        print('%s: %d frames, %d differ' % (name, n, wrong))
        # a sound can count its note out of the table: the original then plays its own variables, for one frame
        bad += wrong > (8 if sound >= 0 else 0)
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
