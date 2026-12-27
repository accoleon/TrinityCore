#!/usr/bin/env python3
"""cmp4.py with1.sqlite without1.sqlite without2.sqlite with2.sqlite : behavior per key over the first 250 s, the four sets side by side;
change = mean with against mean without, spread = the two sets of one build against each other; p = permutation test of the 28 keys against 28."""
import os, sys, statistics as st, random, contextlib
here = os.path.dirname(os.path.abspath(__file__)); files = sys.argv[1:5]; HI = 250
def defs(name):
    src = open(os.path.join(here, name)).read().split('\nA, B = ')[0]; g = {'__name__': 'x'}; sys.argv = ['x']; exec(src, g); return g
bh, au = defs('behave.py'), defs('auras.py')
R = random.Random(1)
def p(a, b):
    o = abs(st.mean(a) - st.mean(b)); P = a + b; c = 0
    for _ in range(4000): R.shuffle(P); c += abs(st.mean(P[:len(a)]) - st.mean(P[len(a):])) >= o - 1e-12
    return c / 4000
def line(label, v, sc=1.0, keys=None, nd=2):
    m = [x * sc for x in v]; w = (m[0] + m[3]) / 2; b = (m[1] + m[2]) / 2
    ch = f'{100*(w/b-1):+7.1f}%' if b else '      -'
    sw = f'{100*abs(m[0]-m[3])/w:6.1f}%' if w else '     -'
    sb = f'{100*abs(m[1]-m[2])/b:6.1f}%' if b else '     -'
    pv = f'{p(keys[0] + keys[3], keys[1] + keys[2]):7.3f}' if keys else ''
    print(f'{label:<42}' + ''.join(f'{x:10.{nd}f}' for x in m) + f'{w:10.{nd}f}{b:10.{nd}f}{ch:>9}{sw:>9}{sb:>9}{pv:>8}')
head = f'{"":<42}{"with1":>10}{"without1":>10}{"without2":>10}{"with2":>10}{"with":>10}{"without":>10}{"change":>9}{"spr with":>9}{"spr w/o":>9}{"p":>8}'
rows = [bh['rows'](f) for f in files]
print(head)
for k in rows[0][0]:
    keys = [[r[k] for r in s] for s in rows]; line(k, [st.mean(x) for x in keys], keys=keys)
A = [au['load'](f) for f in files]
print('\nticks a minute a key\n' + head)
for _, _, s, n in au['TICKS']:
    keys = [a[s, 't'][0] for a in A]
    if any(sum(k) for k in keys): line(n, [st.mean(x) for x in keys], 60 / HI, keys)
print('\ntick interval, ms (mean)\n' + head)
for _, _, s, n in au['TICKS']:
    g = [a[s, 't'][1] for a in A]
    if all(g): line(n, [st.mean(x) for x in g], nd=1)
print('\nbuffs: applied a key\n' + head)
for s, n in au['BUFFS']:
    keys = [a[s][0] for a in A]; line(n, [st.mean(x) for x in keys], keys=keys)
print('\nbuffs: median life, s\n' + head)
for s, n in au['BUFFS']:
    if all(a[s][1] for a in A): line(n, [st.median(a[s][1]) for a in A])
print('\nbuffs that ran out: ms after their duration (median / 99 % / n), by set with1 without1 without2 with2')
q = lambda v, f: sorted(v)[min(len(v) - 1, int(f * len(v)))]
for s, n in au['BUFFS']:
    print(f'{n:<42}' + ''.join(f'{st.median(a[s][2]):8.0f} /{q(a[s][2], .99):4.0f} / {len(a[s][2]):4}' if a[s][2] else f'{"-":>21}' for a in A))
