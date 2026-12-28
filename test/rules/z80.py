#!/usr/bin/env python3
"""Compares the rules as zsdcc compiles them for the Z80 with the rules on this computer.

usage: z80.py [-r] [-n ACTIONS] [-s SEED] [QUEST ...]     -r: with the release's options

rules.py shows that the rules are those of the original. This shows faults of the
compiler, and code that depends on the size of an int. TICKS names z88dk-ticks. The
compiler is the one of z88dk's Docker image, or ZCC, a command that takes its arguments.
"""
import argparse
import concurrent.futures
import os
import random
import re
import subprocess
import sys

import rules

ROOT, OUT = rules.ROOT, rules.OUT
SOURCES = ['test/rules/flat.c'] + ['src/rules/%s.c' % n for n in 'dice world step turn find fight sight morcar magic quest'.split()]
ORG = 0x1000


def build(release):
    os.makedirs(OUT, exist_ok=True)
    subprocess.run(['cc', '-DHOST', '-O1', '-w', '-o', os.path.join(OUT, 'flat')] + [os.path.join(ROOT, p) for p in SOURCES], check=True)
    with open(os.path.join(OUT, 'flat.inc'), 'w') as f:
        f.write('#pragma output CRT_ORG_CODE = 0x%04X\n#pragma output REGISTER_SP = 0xB000\n#pragma output CRT_ENABLE_CLOSE = 0\n'
                '#pragma output CLIB_MALLOC_HEAP_SIZE = 0\n#pragma output CLIB_STDIO_HEAP_SIZE = 0\n' % ORG)
    zcc = [os.environ['ZCC']] if 'ZCC' in os.environ else ['docker', 'run', '--rm', '--user', '%d:%d' % (os.getuid(), os.getgid()), '-e', 'HOME=/tmp',
                                                          '-v', '%s:%s' % (ROOT, ROOT), '-w', ROOT, 'z88dk/z88dk:latest', 'zcc']
    options = ['+zxn', '-vn', '-startup=31', '-clib=sdcc_iy', '-SO3', '--opt-code-size'] + (['--max-allocs-per-node200000'] if release else [])
    subprocess.run(zcc + options + ['-DFLAT', '-m', '-pragma-include:build/test/flat.inc'] + SOURCES + ['-o', 'build/test/flat_z80', '-create-app'],
                   check=True, cwd=ROOT)
    with open(os.path.join(OUT, 'flat_z80.map')) as f:
        end = int(re.search(r'^_finished\s+= \$(\w+)', f.read(), re.M).group(1), 16)
    with open(os.path.join(OUT, 'flat_z80_CODE.bin'), 'rb') as f:
        code = f.read()
    assert ORG + len(code) < 0xA800, len(code)
    return code, end


def play(q, seed, n, code, end):
    game, shop = rules.orig.memory('GAME'), rules.orig.memory('SHOP')
    m = bytearray(65536)
    with open(os.path.join(ROOT, 'src', 'rules', 'rules.h')) as f:
        parts = re.findall(r'\{ 0x(\w+), (\d+) \}', re.search(r'#define LORE_LIST (.*?)\n#define', f.read(), re.S).group(1))
    lore = b''.join(game[int(a, 16):int(a, 16) + int(k)] for a, k in parts)
    m[0x800:0x800 + len(lore)] = lore
    m[0xB000:0xC000] = shop[0xF000:0x10000]
    m[0xC000:0xE000] = game[0xA800:0xC800]
    name = 'LEV1' if q <= 7 else 'LEV8'
    lev = rules.orig.memory(name) + bytes(4096)
    at = rules.word(shop, 0x66E6 + 2 * (q - 1) - 0x5B00 + 0xDB58)
    m[0xF800:0x10000] = lev[at:at + 0x800]
    assert len(m) == 65536
    s = random.Random(seed * 100 + q).randrange(1, 65536)
    m[0x100], m[0x102], m[0x103], m[0x104], m[0x105] = q - 1, s & 255, s >> 8, n & 255, n >> 8
    base = os.path.join(rules.TEMP, 'hqflat%d_%d_%d' % (q, seed, os.getpid()))
    with open(base + '.in', 'wb') as f:
        f.write(m)
    subprocess.run([os.path.join(OUT, 'flat'), base + '.in', base + '.host'], check=True)
    m[ORG:ORG + len(code)] = code
    m[0x180:0x186] = bytes([0x31, 0xF0, 0x0F, 0xC3, ORG & 255, ORG >> 8])
    with open(base + '.in', 'wb') as f:
        f.write(m)
    subprocess.run([rules.TICKS, '-mz80n', '-pc', '0180', '-end', '%04x' % end, '-counter', '2000000000', '-output', base + '.z80', base + '.in'], capture_output=True)
    a, b = (open(base + e, 'rb').read()[0x200:0x200 + 2 * n] for e in ('.host', '.z80'))
    for e in ('.in', '.host', '.z80'):
        os.unlink(base + e)
    wrong = next((i for i in range(n) if a[2 * i:2 * i + 2] != b[2 * i:2 * i + 2]), None)
    return 'quest %d, seed %d: %s' % (q, seed, 'the same for %d actions' % n if wrong is None else 'DIFFERENT from action %d' % wrong), wrong is not None


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('-r', action='store_true')
    p.add_argument('-n', type=int, default=700, help='at most 700')
    p.add_argument('-s', type=int, default=1)
    p.add_argument('quests', type=int, nargs='*')
    a = p.parse_args()
    code, end = build(a.r)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        out = list(pool.map(lambda q: play(q, a.s, a.n, code, end), a.quests or range(1, 15)))
    print('\n'.join(t for t, _ in out))
    sys.exit(any(bad for _, bad in out))


if __name__ == '__main__':
    main()
