#!/usr/bin/env python3
"""Compares src/rules, on this computer, with the original's code.

usage: rules.py [-n ACTIONS] [-s SEED] [-j JOBS] [-v] [QUEST ...]     quests 1 to 14

The original runs in z88dk-ticks (TICKS names it). Its drawing, waits and keys are
taken out, and its random numbers come from a table. Before each action both have
the same memory. After it, the state, the texts and the sounds must be the same.
"""
import argparse
import concurrent.futures
import os
import random
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402

OUT = os.path.join(ROOT, 'build', 'test')
TICKS = os.environ.get('TICKS', 'z88dk-ticks')
HOST = os.path.join(OUT, 'host')
TEMP = tempfile.gettempdir()
RANDOM, LOG, HELP, DRIVER, END = 0x1000, 0x2000, 0x3000, 0x3800, 0x3BF0
HEROES, MONSTERS, OBJECTS = 0xA9EB, 0x6C0C, 0x6A8E
STEPS = [0x84A0, 0x837F, 0x82F3, 0x840B]        # south, east, west, north
OVER = (0x5B00, 0xDB58, 0x11EE)


def word(m, a):
    return m[a] | m[a + 1] << 8


def poke(m, a, *values):
    m[a:a + len(values)] = bytes(values)


def w(v):
    return [v & 255, v >> 8]


def patched():
    """The original with nothing that draws, waits or reads keys."""
    m = orig.memory('GAME')
    shop = orig.memory('SHOP')
    m[0xFCDC:0xFF4C] = shop[0xFCDC:0xFF4C]      # the furniture on the map, which it reads from another bank
    for a in (0x8C21, 0x8D2B, 0x9003, 0x9C44, 0x9C43, 0x9C61, 0x9C53, 0x9C06, 0x9C16, 0x9C6F, 0x9C76, 0x9C85, 0x9BF7, 0x9C8B, 0x8038, 0x803E,
              0x9D7A, 0x9D78, 0x9D75, 0x9520, 0xA3D9, 0xA3DC, 0xA3F5, 0xA40C, 0xA503, 0xA79A, 0xA53A, 0xA584, 0xA7BC, 0xA8E4, 0xA900, 0x8B8C,
              0x8AA7, 0x881C, 0x8A68, 0x8BFC, 0x8DCB, 0x8DD2, 0x9CE2, 0x9CE4, 0x9CEB, 0x9692, 0x967E, 0x96BE, 0x96AA, 0x96EB, 0x95E6,
              0x8E8E, 0x8E92, 0x9A29, 0x7703, 0x8838, 0x9ABA, 0x9ABC, 0xA503):
        m[a] = 0xC9
    for a in (0x802F, 0x9D3D):                  # they wait for an interrupt
        assert m[a] == 0x76, hex(a)
        m[a] = 0
    note = HELP                                 # hl to the log
    code = [0xE5, 0xD5, 0xEB, 0x2A, 0xFE, 0x1F, 0x73, 0x23, 0x72, 0x23, 0x22, 0xFE, 0x1F, 0xD1, 0xE1, 0xC9]
    poke(m, note, *code)
    text = HELP + 32                            # ix to the log
    poke(m, text, 0xE5, 0xDD, 0xE5, 0xE1, 0xCD, *w(note), 0xE1, 0xC9)
    for a in (0x8DF9, 0x992F, 0x9D72):
        poke(m, a, 0xC3, *w(text))
    sound = HELP + 48                           # e to the log
    poke(m, sound, 0xE5, 0x6B, 0x26, 0, 0xCD, *w(note), 0xE1, 0xC9)
    poke(m, 0x7BA1, 0xC3, *w(sound))
    number = HELP + 64                          # a: the next number, c: the die that it gives
    poke(m, number, 0xE5, 0x2A, 0xFE, 0x0F, 0x7E, 0x23, 0x22, 0xFE, 0x0F, 0x26, HELP + 256 >> 8, 0x6F, 0x4E, 0xE1, 0x06, 0, 0xC9)
    for r in range(128):
        m[HELP + 256 + r] = (194 - (r >> 1)) % 6 if r > 1 else 4
    poke(m, 0x9BE7, 0xC3, *w(number))
    yes = HELP + 96                             # a question: the next number says yes or no
    poke(m, yes, 0xCD, *w(text), 0xC5, 0xCD, *w(number), 0xC1, 0xE6, 1, 0x32, 0xAB, 0xA9, 0xC9)
    poke(m, 0x8D86, 0xC3, *w(yes))
    # the attack again: only a mark
    poke(m, 0x740E, 0x3E, 1, 0x32, 0xF0, 0x0F, 0xC9)
    m[0x7352] = 0xC9                            # an attack, up to the choice of the target
    m[0x6E4D] = 0xC9                            # a turn, up to the dice
    m[0x6F4F] = 0xC9                            # the movement dice, one throw
    return m


BASE = patched()


def ticks(m, code, name):
    m = bytearray(m)
    poke(m, DRIVER, *(code + [0xC3, *w(END)]))
    a, b = os.path.join(TEMP, name + '.in'), os.path.join(TEMP, name + '.out')
    with open(a, 'wb') as f:
        f.write(m)
    r = subprocess.run([TICKS, '-mz80', '-pc', '%04x' % DRIVER, '-end', '%04x' % END, '-counter', '400000000', '-output', b, a],
                       capture_output=True, text=True, timeout=60)
    with open(b, 'rb') as f:
        out = bytearray(f.read())
    os.unlink(b)
    if len(out) < 65536 or out[0x0FF1] != 1:
        shutil.move(a, os.path.join(OUT, 'stuck.bin'))
        raise RuntimeError('the original does not come back: ' + r.stdout[-300:] + r.stderr[-300:])
    os.unlink(a)
    return out[:65536]


def call(*addresses):
    return [x for a in addresses for x in (0xCD, *w(a))]


REGISTERS = [0xFD, 0x2A, 0xE3, 0xA9, 0xDD, 0x2A, 0xE5, 0xA9]    # iy: the hero, ix: the object
REDRAW = call(0x873A, 0x87B9)


def redraw_if_alive(m):
    """The hero of the turn, when alive: view, as at the end of each action."""
    return REGISTERS + [0xFD, 0x7E, 0, 0xB7, 0x28, 6] + REDRAW


def original(m, code, name):
    start = [0xF3, 0x31, 0x7D, 0x6D] + REGISTERS
    return ticks(m, start + code + redraw_if_alive(m) + [0x3E, 1, 0x32, 0xF1, 0x0F], name)


host = None


def ours(m, command, name):
    global host
    if not host:
        host = subprocess.Popen([HOST], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    host.stdin.write(command.encode() + b'\n' + bytes(m))
    host.stdin.flush()
    out = bytearray(host.stdout.read(65536))
    if len(out) != 65536:
        host = None
        raise RuntimeError('host: ' + command)
    return out


HERO = 'alive x y room cell cell body mind figure gold gold spells spells2 finds weapons armour items weapon_on finds_on armour_on attack defend spell items_on flags id'.split()
MONSTER = 'type x y room cell cell flags points picture kind'.split()
STATE = {'moves': 0xA992, 'acts': 0xA991, 'once': 0xA9AA, 'over': 0xA990, 'dice': 0xA9BB, 'trap': 0xA9B9, 'walk': 0xA9BF, 'event': 0xA9B7,
         'event_had': 0xA9B8, 'woken': 0xA9BA, 'finder': 0xA9B6, 'first_out': 0xA9B4, 'hoard': 0xA9B5, 'gone': 0xA9BD, 'sprung': 0xA9BC,
         'door': 0xA9C5, 'door+1': 0xA9C6, 'kind_of_attack': 0xA9AE, 'numbers': 0x0FFE, 'log': 0x1FFE, 'again': 0x0FF0, 'sound': 0x727A}


def differences(a, b, skip=()):
    out = []
    for i in range(5):
        for k, n in enumerate(HERO):
            at = HEROES + 26 * i + k
            if n != 'cell' and a[at] != b[at]:
                out.append('hero %d %s: %02x is %02x' % (i, n, a[at], b[at]))
    for i in range(25):
        for k, n in enumerate(MONSTER):
            at = MONSTERS + 10 * i + k
            if n != 'cell' and a[at] != b[at]:
                out.append('monster %d %s: %02x is %02x' % (i, n, a[at], b[at]))
    for p, n in enumerate(('rooms', 'walls', 'things')):
        for c in range(494):
            at = 0x6200 + 512 * p + c
            if a[at] != b[at]:
                out.append('%s %d,%d: %02x is %02x' % (n, c % 26, c // 26, a[at], b[at]))
    for i in range(43):
        for n, at in (('find', 0x6BB6 + i), ('trap', 0x6BE1 + i), ('known', 0xC477 + 4 * i)):
            if a[at] != b[at]:
                out.append('%s of room %d: %02x is %02x' % (n, i, a[at], b[at]))
    for i in range(4):
        if a[0x900C + i] != b[0x900C + i]:
            out.append('lives %d: %02x is %02x' % (i, a[0x900C + i], b[0x900C + i]))
    end = a.index(0xFF, 0x95BB) + 1
    if a[0x95BB:end] != b[0x95BB:end]:
        out.append('cards')
    for n, at in STATE.items():
        if a[at] != b[at] and n not in skip:
            out.append('%s: %02x is %02x' % (n, a[at], b[at]))
    la, lb = (m[LOG:word(m, 0x1FFE)] for m in (a, b))
    if la != lb:
        out.append('log: %s is %s' % (' '.join('%04x' % word(la, i) for i in range(0, len(la), 2)), ' '.join('%04x' % word(lb, i) for i in range(0, len(lb), 2))))
    return out


def fresh(m, rng):
    m[RANDOM:RANDOM + 0x200] = bytes(rng.randrange(128) for _ in range(0x200))
    poke(m, 0x0FFE, *w(RANDOM))
    poke(m, 0x1FFE, *w(LOG))
    m[0x0FF0] = m[0x0FF1] = m[0x727A] = 0


def begin(quest, rng, name):
    """A quest from its file, in both, with heroes that have some things."""
    m = bytearray(BASE)
    bank = orig.data('LEV1' if quest < 7 else 'LEV8')
    first = orig.FILES['LEV1' if quest < 7 else 'LEV8'][2]
    shop = orig.memory('SHOP')
    over = shop[OVER[1]:OVER[1] + OVER[2]]
    at = word(over, 0x66E6 + 2 * quest - OVER[0])
    m[0x4000:0x4000 + 0xA00] = (bank + bytes(0xA00))[at - first:at - first + 0xA00]
    for i in range(4):
        h = HEROES + 26 * i
        m[h + 6] = m[0x7E59 + i]
        m[0x900C + i] = 0xFF if rng.random() < .9 else 0
        m[h + 9] = rng.randrange(200)
        m[h + 13], m[h + 14] = rng.randrange(32), rng.randrange(128) if i != 3 else 1
        m[h + 15] = rng.randrange(16) | (0x80 if i == 1 or rng.random() < .3 else 0)
        if i > 1:
            m[h + 11], m[h + 12] = rng.randrange(64), rng.randrange(64)
    if not any(m[0x900C:0x9010]):
        m[0x900C] = 0xFF
    fresh(m, rng)
    m[RANDOM + 1:RANDOM + 4] = bytes([m[RANDOM]]) * 3       # quest 6 mixes the cards four times, and the last one counts
    m[0xA987] = quest
    # its own way: the menus' code, from the place where the bank is in, with the bytes at 0x4000 in place of the bank's
    o = bytearray(m)
    o[OVER[0]:OVER[0] + OVER[2]] = over
    o[0xD000:0xDA00] = m[0x4000:0x4A00]
    o[0xFA00:0xFD00] = bytes(0x300)
    poke(o, 0x66E6 + 2 * quest, 0, 0xD0)
    poke(o, 0x956A, 0xCD, 0xE7, 0x9B, 0xC9)     # the cards, below
    o = ticks(o, [0xF3, 0x31, 0x00, 0x3E] + call(0x5B3F) + [0x3E, 1, 0x32, 0xF1, 0x0F], name)
    for a in range(OVER[0], 0x6200):
        o[a] = m[a]
    order = (o[RANDOM] >> 3)
    with open(os.path.join(ROOT, 'src', 'rules', 'find.c')) as f:
        rows = [l for l in f if l.startswith('    { ')]
    o[0x95BB:0x95D4] = bytes(int(v) for v in rows[order].strip(' {},\n').split(','))
    o[0x95D4] = 0xFF
    poke(o, 0xA9E7, 0xD4, 0x95)
    poke(o, 0xA9E3, *w(HEROES))
    poke(o, 0xA9E5, *w(OBJECTS))
    b = ours(m, 'quest %d %d' % (quest, 0x4000), name)
    # the first view is not a part of this in the original
    o = original(o, REDRAW, name)
    fails = differences(o, b, ('numbers',))
    return o, fails


def set_turn(m, i):
    m[0xA99E] = i
    poke(m, 0xA9E3, *w(HEROES + 26 * i))
    poke(m, 0xA9E5, *w(OBJECTS + 18 * i if i < 4 else 0x6B78))


def actions(m, rng):
    """One action that is possible now: (words for the host, code for the original)."""
    i = m[0xA99E]
    h = HEROES + 26 * i
    if not m[h] or m[0xA990]:
        alive = [k for k in range(5) if m[HEROES + 26 * k]]
        if i == 4 or not [k for k in alive if k > i]:
            if not m[0x0FF2]:
                return 'morcar', call(0x9CF4)
            m[0x0FF2] = 0
            nexts = alive
        else:
            nexts = [k for k in alive if k > i]
        if not nexts:
            return None, None
        i = nexts[0]
        set_turn(m, i)
        m[0xA990] = 1                           # a lost turn does not clear it
        return 'turn %d' % i, [0x11, *w(OBJECTS + 18 * i if i < 4 else 0x6B78), 0x21, *w(HEROES + 26 * i), 0x3E, i] + call(0x6DDD)
    r = rng.random()
    acts, moves = m[0xA991], m[0xA992]
    if not acts and not moves and m[0xA9BB]:
        return 'dice', call(0x6F3A)
    foes = [k for k in range(25) if m[MONSTERS + 10 * k]]
    seen = [k for k in foes if m[0x6200 + 26 * m[MONSTERS + 10 * k + 2] + m[MONSTERS + 10 * k + 1]] & 0x40]
    if m[h + 22]:                               # a spell waits for its target
        what = m[0x7B6D + m[h + 22] - 1]
        if what & 4 and (rng.random() < .3 or not what & 3):
            c = rng.randrange(494)
            return 'cast 6 %d' % c, [0x21, *w(0x6600 + c), 0x22, 0xC7, 0xA9] + call(0x7916)
        if what & 2 and seen and (not what & 1 or rng.random() < .6):
            k = rng.choice(seen)
            f = MONSTERS + 10 * k
            return 'cast 5 %d' % k, [0x21, *w(f), 0x22, 0xCB, 0xA9, 0x21, *w(0x6600 + 26 * m[f + 2] + m[f + 1]), 0x22, 0xC7, 0xA9] + call(0x791D)
        if what & 1:
            k = rng.choice([k for k in range(5) if m[HEROES + 26 * k]])
            t = HEROES + 26 * k
            return 'cast %d' % k, [0x21, *w(0x6600 + 26 * m[t + 2] + m[t + 1]), 0x22, 0xC7, 0xA9, 0x3E, k] + call(0x793A)
        m[h + 22] = 0
    if r < .62:
        way = rng.randrange(4)
        code = [0x21, *w(STEPS[way]), 0x22, 0xC3, 0xA9, 0x3E, 1, 0x32, 0xBF, 0xA9, *REGISTERS[4:], 0xDD, 0x36, 0, 1]
        one = REGISTERS + [0xDD, 0x36, 0, 1] + call(0xA11C)
        return 'step %d' % way, code + call(0x6FD7) + one + redraw_if_alive(m) + one
    if r < .66:
        return 'doors', call(0x727B)
    if r < .72:
        t = rng.randrange(2)
        return 'search %d' % t, call(0x8059) + (call(0x80B4 if t else 0x8084) if i != 4 and not acts & 2 else [])
    if r < .82 and seen:
        k = rng.choice(seen)
        near = [k for k in seen if abs(m[MONSTERS + 10 * k + 1] - m[h + 1]) < 2 and abs(m[MONSTERS + 10 * k + 2] - m[h + 2]) < 2]
        if near and rng.random() < .8:
            k = rng.choice(near)
        code = call(0x7316)
        if i != 4 and not acts & 2 and not m[h + 15] & 0x20:
            code += [0x21, *w(MONSTERS + 10 * k), 0x22, 0xCB, 0xA9] + call(0x737E)
        return 'attack %d' % k, code
    if r < .95:
        group = rng.choice([0, 1, 2, 3, 4, 4, 4, 5, 6])
        entry = [0, 1, 2, 4, 3, 7, 9][group]
        n = rng.randrange(8 if group == 4 else 5)
        at = 0x7FB9 + 6 * entry
        return 'use %d %d' % (group, n), [0xFD, 0x2A, 0xE3, 0xA9, 0xDD, 0x21, *w(at), 0x16, (m[at + 2] + n) & 255] + call(word(m, at + 4))
    return 'end', call(0x725B)


def shake(m, rng):
    """Now and then, something that takes long to happen by itself."""
    h = HEROES + 26 * m[0xA99E]
    if rng.random() < .15:
        m[h + 16] = rng.randrange(128)
    if rng.random() < .1:
        m[h + 11], m[h + 12] = rng.randrange(64), rng.randrange(64)
    if rng.random() < .1 and m[h]:
        m[h + 6] = rng.randrange(1, 9)
    if rng.random() < .1:
        m[0xA991] = 0
        m[0xA992] = 12
    if rng.random() < .05:                      # to another place
        spots = [c for c in range(494) if m[0x6200 + c] & 63 and not m[0x6600 + c]
                 and all(word(m, HEROES + 26 * k + 1) != (c % 26 | c // 26 << 8) for k in range(5))]
        c = rng.choice(spots)
        poke(m, h + 1, c % 26, c // 26, m[0x6200 + c] & 63, *w(0x6400 + c))


def play(quest, seed, n, verbose):
    rng = random.Random(seed * 100 + quest)
    name = 'q%d_%d_%d' % (quest, seed, os.getpid())
    m, fails = begin(quest, rng, name)
    log, counts = [], {}
    if fails:
        return quest, ['the start'], fails[:12], counts
    m[0xA99E] = 9
    m[0x0FF2] = 1
    set_turn(m, 0)
    m[0xA990] = 1
    m[0xA99E] = 0
    poke(m, 0xA9E3, *w(HEROES))
    first = [k for k in range(4) if m[HEROES + 26 * k]][0]
    for step in range(n):
        if step == 0:
            set_turn(m, first)
            words, code = 'turn %d' % first, [0x11, *w(OBJECTS + 18 * first), 0x21, *w(HEROES + 26 * first), 0x3E, first] + call(0x6DDD)
        else:
            if m[HEROES + 26 * m[0xA99E]]:
                before = bytes(m)
                shake(m, rng)
                if m != before:
                    m = original(m, [], name)   # the state is as after a view
            words, code = actions(m, rng)
            if not words:
                break
        fresh(m, rng)
        log.append(words)
        try:
            a = original(m, code, name)
        except RuntimeError as e:
            return quest, log[-6:], [str(e)], counts
        b = ours(m, words, name)
        d = differences(a, b, ('moves',) if words == 'morcar' else ())    # Morcar counts there
        if verbose:
            print(quest + 1, words, 'hero at', a[HEROES + 26 * a[0xA99E] + 1], a[HEROES + 26 * a[0xA99E] + 2])
        if d:
            return quest, log[-6:], d[:12], counts
        kind = words.split()[0] + (' ' + words.split()[1] if words.split()[0] in ('use', 'cast') else '')
        counts[kind] = counts.get(kind, 0) + 1
        m = a
        if words == 'morcar':
            m[0x0FF2] = 1
        elif words.startswith('turn'):
            m[0x0FF2] = 0
        if m[0xA9BD] == 15 and not m[HEROES + 104]:
            break
    return quest, None, None, counts


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('-n', type=int, default=200)
    p.add_argument('-s', type=int, default=1, help='the first seed')
    p.add_argument('-k', type=int, default=1, help='how many seeds')
    p.add_argument('-j', type=int, default=max(1, (os.cpu_count() or 4) // 4))
    p.add_argument('-v', action='store_true')
    p.add_argument('quests', nargs='*', type=int)
    a = p.parse_args()
    os.makedirs(OUT, exist_ok=True)
    src = os.path.join(ROOT, 'src', 'rules')
    subprocess.run(['cc', '-O1', '-Wall', '-Wextra', '-DHOST', '-o', HOST, os.path.join(ROOT, 'test', 'rules', 'host.c')]
                   + [os.path.join(src, f) for f in sorted(os.listdir(src)) if f.endswith('.c') and f != 'calls.c'], check=True)
    jobs = [(q - 1, s) for s in range(a.s, a.s + a.k) for q in a.quests or range(1, 15)]
    bad, total = 0, {}
    with concurrent.futures.ProcessPoolExecutor(1 if a.v else a.j) as pool:
        for (q, s), f in [(j, pool.submit(play, *j, a.n, a.v)) for j in jobs]:
            try:
                _, log, d, counts = f.result()
            except RuntimeError as e:
                log, d, counts = ['?'], [str(e)], {}
            for k, v in counts.items():
                total[k] = total.get(k, 0) + v
            if log:
                bad += 1
                print('quest %d, seed %d: %s\n    %s' % (q + 1, s, ', '.join(log), '\n    '.join(d)))
    print('%d games, %d with a difference. %s' % (len(jobs), bad, ', '.join('%s %d' % i for i in sorted(total.items()))))
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
