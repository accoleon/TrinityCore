#!/usr/bin/env python3
"""stance_taken.py DB:RUNS: damage our Arms Warrior takes at bosses by the second since Defensive Stance went up, as a share of its maximum health a span, per boss, with the spells; only the spans over 7 s."""
import sys, collections as C
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil
mpc = abil.mpc; BOSS = {241812: 'Hoardmonger', 244100: 'Sentinel', 246404: 'Nalorakk'}; T = C.defaultdict(lambda: C.defaultdict(float)); SP = C.defaultdict(lambda: C.defaultdict(C.Counter)); n = C.Counter()
db = mpc.Ours(sys.argv[1])
for P in db.parties():
    for g, m in P.members.items():
        if m['spec'] != 'Warrior-Arms': continue
        done = [(t, d['target_entry']) for t, _, d in db.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry') in BOSS]
        tk = [(t, d) for t, _, d in db.rows([g], 'damage', 'taken', P.start, P.last, P.run)]
        sw = sorted((t, x == 386208) for t, x, _, _ in mpc.our_casts(P, g, P.start, P.last, ('rotation', 'heal', 'cooldown', 'kick')) if x in (386208, 386164)); cur = None
        for t, on in sw:
            if on and cur is None: cur = t
            elif not on and cur is not None:
                b = [e for a, e in done if cur <= a < t]
                if b and t - cur > 7000 and t - cur < 14000:
                    b = BOSS[b[0]]; n[b] += 1
                    for a, d in tk:
                        if cur <= a < t and d.get('max_hp'):
                            v = (d.get('damage') or 0) / d['max_hp'] * 100; T[b][(a - cur) // 1000] += v; SP[b][(a - cur) // 1000][d['spell']] += 1
                cur = None
for b in T: print(b, n[b], 'spans;', '  '.join(f"{s}s {T[b][s] / n[b]:.1f}% {dict(SP[b][s].most_common(2))}" for s in sorted(T[b])))
