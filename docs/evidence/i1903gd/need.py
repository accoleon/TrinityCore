"""need.py: what the healer casts by the state of the party when the cast starts: lowest member's health, members at 90 percent or less; idle time by state. Reads sides.pkl
Health is the last logged one within 6 s (full when none). A cast occupies its cast time or the 1.2 s global cooldown (need_lib.py); the rest is free time."""
import os, pickle, collections, bisect, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import where, need_lib as nl
R = where.R; DMG = {51505, 470411, 188443, 188196, 188389}; HEAL = {1064, 77472, 8004, 61295, 73685}; TOT = {5394, 444995, 108287, 1267068, 98008, 108280, 383013}; OFF = {378081, 108271, 79206, 57994, 58875, 114052, 108287, 2825, 32182}
def grp(s): return 'damage' if s in DMG else 'heal' if s in HEAL else 'totem' if s in TOT else 'other'
def state(r, t):
    v = []
    for m, h in r['hp'].items():
        i = bisect.bisect_right(h, (t, 9)) - 1
        if i >= 0 and t - h[i][0] < 6: v.append((m, h[i][1]))
        else: v.append((m, 1.0))
    return v
B = ((.95, 9, '95+'), (.9, .95, '90-95'), (.8, .9, '80-90'), (.6, .8, '60-80'), (-1, .6, '<60'))
def band(x): return next(n for a, b, n in B if a <= x < b)
T = collections.defaultdict(lambda: collections.Counter())
for r in R:
    al = where.alive(r); hd = where.hdead(r) if r['side'] == 'ours' else 1e9; k = r['label'] if r['side'] == 'ref' else 'ours'; dead = {}
    for t, m in r['dead']: dead.setdefault(m, t) if r['side'] == 'ours' else None
    hold = [(a, b, s) for a, b, s, ok in r['holds']]; hs = {}
    for a, b, s in hold: hs.setdefault(round(a), []).append((a, b, s))
    oc = nl.occ(r)
    for s in range(int(min(r['end'], hd))):
        p = where.place(r, al, s)
        if not p: continue
        v = [h for m, h in state(r, s + .5) if not (m in dead and dead[m] <= s)]
        if not v: continue
        b = band(min(v)); T[k, p][b, 'sec'] += 1; T[k, p][b, 'free'] += 1 - sum(oc[s * 10:s * 10 + 10]) / 10
    for t, s in r['casts']:
        p = where.place(r, al, t)
        if not p or t >= hd or s in OFF: continue
        st0 = next((a for a, b, x in reversed(hs.get(round(t), []) + hs.get(round(t) - 1, []) + hs.get(round(t) - 2, [])) if x == s and a <= t <= b + .3), t)
        v = [h for m, h in state(r, st0 - .05) if not (m in dead and dead[m] <= t)]
        if v: T[k, p][band(min(v)), grp(s)] += 1
for p in ('The Hoardmonger', 'Sentinel of Winter', 'Nalorakk', 'trash 10-99', 'trash 5-9', 'trash 2-4', 'trash 1-1'):
    print('##', p, ': share of the time | casts a minute damage/heal/totem/other | free share, by the lowest living member')
    for k in ('+24', '+25', '+25b', '+25c', '+22', '+19', '+18', '+17', 'ours'):
        c = T.get((k, p)); 
        if not c: continue
        n = sum(c[b[2], 'sec'] for b in B)
        print(f'{k:5s} {n:5d}s ' + ' | '.join(f"{b[2]:>5s} {100 * c[b[2], 'sec'] / n:3.0f}% {'/'.join(f'{60 * c[b[2], g] / max(1, c[b[2], chr(115) + chr(101) + chr(99)]):4.1f}' for g in ('damage', 'heal', 'totem', 'other'))} {100 * c[b[2], 'free'] / max(1, c[b[2], 'sec']):3.0f}%" for b in B) + f" | free {100 * sum(c[b[2], 'free'] for b in B) / n:.0f}%")
