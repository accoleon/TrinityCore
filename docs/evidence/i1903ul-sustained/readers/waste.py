"""A Flowing Elements charge spent while an Overcharge! is still unspent: the generator, how long after the gain, the state. waste.py DB [SHOW]"""
from base import *
import json
from out import seconds, BINS
spec = 'Shaman-Elemental'; d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); A = C.Counter(); B = C.Counter(); show = int(sys.argv[2]) if len(sys.argv) > 2 else 12; W_ = 0
for s in ours(sys.argv[1]):
    g = next(g for g, m in s.mem.items() if mc.SPEC_NAMES.get(m[0]) == spec)
    q = lambda a: d.execute('select t,what,stacks from member_aura where guid=? and spell=? and run_id=? order by t', (g, a, s.run)).fetchall()
    fe, oc, mote = q(1300219), q(1300222), q(260734); casts = [(t, SPELLS.name(json.loads(p).get('spell', 0)), json.loads(p)) for t, p in d.execute("select t,payload from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') order by t", (s.run, g))]
    up = lambda rows, t: (lambda r: bool(r) and r[-1][1] != 2)([x for x in rows if x[0] <= t])
    for t, w, st_ in fe:
        if w not in (1, 2): continue
        on = [x for x in oc if x[0] < t - 60]
        if not on or on[-1][1] == 2: continue      # none unspent before this charge
        if any(x[1] == 2 and t - 60 <= x[0] <= t + 60 for x in oc): continue
        W_ += 1; gain = on[-1][0]; seq = [(round((c[0] - gain) / 1000, 2), c[1]) for c in casts if gain - 2500 <= c[0] <= t + 300]
        gen = [c for c in seq if c[1] in ('Lightning Bolt', 'Chain Lightning', 'Lava Burst')]
        mv = d.execute('select x,y from member_sample where guid=? and run_id=? and t between ? and ? order by t', (g, s.run, gain, t)).fetchall(); walk = sum(((a[0] - b_[0]) ** 2 + (a[1] - b_[1]) ** 2) ** .5 for a, b_ in zip(mv, mv[1:])) / 100
        k = round((t - gain) / 1000, 1); A['under .5 s' if k < .5 else 'under 1.6 s' if k < 1.6 else 'under 3 s' if k < 3 else 'more'] += 1; B[gen[-1][1] if gen else '?', 'walks' if walk > 3 else 'stands', 'MotE' if up(mote, t - 60) else '-'] += 1
        if show: show -= 1; print(s.name, round((gain - s.st) / 1000, 1), f'charge gone {k} s after the gain, walked {walk:.0f}', seq, len(s._tg.get(int((t - s.st) / 1000), ())) if hasattr(s, '_tg') else '')
n = len(ours(sys.argv[1])); print('lost a key', round(W_ / n, 1), {k: round(v / n, 1) for k, v in A.items()}); print({' '.join(k): round(v / n, 1) for k, v in B.most_common()})
