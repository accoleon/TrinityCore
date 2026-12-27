#!/usr/bin/env python3
"""auras.py A.sqlite B.sqlite [SECONDS] : lives and ticks of named auras in two sets, per key over the first SECONDS (250), with a permutation test of the keys.
A buff's life is the time from its row 'applied' to its row 'ended'; one that ran out (nothing left at its end) and was not refreshed is compared with its duration.
A tick interval is the time between two ticks of one caster on one target, up to 1.6 times the median."""
import collections, random, sqlite3, statistics as st, sys
HI = int(sys.argv[3]) if len(sys.argv) > 3 else 250
BUFFS = [(77535, 'Blood Shield (shield)'), (207203, 'Frost Shield (shield)'), (273947, 'Hemostasis (stacks)'), (157128, 'Saved by the Light'), (1229746, 'Arcanoweave Insight'), (432607, 'Holy Bulwark'), (199854, 'Tactician'), (465, 'Devotion Aura (permanent)')]
TICKS = [('damage_done', 'kind=2', 388539, 'Rend (bleed)'), ('damage_done', 'kind=2', 262115, 'Deep Wounds (bleed)'), ('damage_done', 'kind=2', 55078, 'Blood Plague'), ('damage_done', 'kind=2', 188389, 'Flame Shock'),
         ('heal_done', 'flags&2', 202147, 'Second Wind (heal)'), ('heal_done', 'flags&2', 1231418, 'Recuperate (channel, heal)'), ('heal_done', 'flags&2', 1232065, 'Food & Drink (channel, heal)')]
R = random.Random(1)
def p(a, b):
    o = abs(st.mean(a) - st.mean(b)); P = a + b; c = 0
    for _ in range(4000): R.shuffle(P); c += abs(st.mean(P[:len(a)]) - st.mean(P[len(a):])) >= o - 1e-12
    return c / 4000
def load(path):
    db = sqlite3.connect(path); runs = db.execute('select instance_id, started_ms from keystone_run').fetchall(); out = {}
    for spell, _ in BUFFS:
        n, life, err, present = [], [], [], []
        for inst, s in runs:
            open_, k, pr = {}, 0, 0
            for t, g, c, w, d in db.execute('select t, guid, caster, what, duration_ms from member_aura where instance_id=? and spell=? and t between ? and ? order by id', (inst, spell, s, s + HI * 1000)):
                if w == 0: open_[g, c] = (t, d); k += 1
                elif w == 3: pr += 1
                elif w == 2 and (g, c) in open_:
                    t0, d0 = open_.pop((g, c)); life.append((t - t0) / 1000)
                    if d == 0 and d0 and abs(t - t0 - d0) < 400: err.append(t - t0 - d0)
            n.append(k); present.append(pr)
        out[spell] = (n, life, err)
    for table, cond, spell, _ in TICKS:
        n, gaps, amount = [], [], []
        for inst, s in runs:
            last, k = {}, 0
            for t, g, u in db.execute(f'select t, guid, target from {table} where instance_id=? and spell=? and {cond} and t between ? and ? order by t', (inst, spell, s, s + HI * 1000)):
                k += 1
                if (g, u) in last: gaps.append(t - last[g, u])
                last[g, u] = t
            n.append(k)
        m = st.median(gaps) if gaps else 0; gaps = [x for x in gaps if x <= 1.6 * m]; out[spell, 't'] = (n, gaps)
    return out
A, B = load(sys.argv[1]), load(sys.argv[2]); q = lambda v, f: sorted(v)[min(len(v) - 1, int(f * len(v)))] if v else float('nan'); med = lambda v: st.median(v) if v else float('nan')
print(f'{"":<30}{"applied a key":>18}{"p":>7}{"median life (s)":>18}{"ran out: ms later than its duration, median and 99 %":>56}')
for s, n in BUFFS:
    a, b = A[s], B[s]; print(f'{n:<30}{st.mean(a[0]):9.1f}{st.mean(b[0]):9.1f}{p(a[0], b[0]):7.3f}{med(a[1]):9.2f}{med(b[1]):9.2f}{med(a[2]):20.0f} /{q(a[2], .99):4.0f} (n {len(a[2])}){med(b[2]):8.0f} /{q(b[2], .99):4.0f} (n {len(b[2])})')
print(f'\n{"":<30}{"ticks a key":>18}{"p":>7}{"tick interval ms: median":>28}{"mean":>18}')
for _, _, s, n in TICKS:
    a, b = A[s, 't'], B[s, 't']; print(f'{n:<30}{st.mean(a[0]):9.1f}{st.mean(b[0]):9.1f}{p(a[0], b[0]):7.3f}{med(a[1]):19.0f}{med(b[1]):9.0f}{(st.mean(a[1]) if a[1] else 0):12.1f}{(st.mean(b[1]) if b[1] else 0):9.1f}')
