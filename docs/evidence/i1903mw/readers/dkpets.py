#!/usr/bin/env python3
"""dkpets.py: the logged Death Knight summons. Per run: before mitigation and noncritical, Blood Beast and Rune Weapon hits against the same player's Risen
Ghoul swing (0.474 of its attack power over 2 s); swing and cast gaps; enemies a cast of the player and of one rune weapon strikes; rune weapon plague
ticks after the weapon's last other hit."""
import statistics as S, collections as C, json, glob
import abil
mpc = abil.mpc; ROOT = abil.ROOT
RUNS = []
for f in sorted(glob.glob(str(ROOT / 'docs/reference/mplus/den-of-nalorakk/*.json'))):
    d = json.load(open(f))
    if any(p['spec'] in ('Blood', 'Unholy') for p in d.get('players') or d.get('roster') or []): RUNS.append(str(d['run_id']))
for rid, r, end in abil.refs([x for x in RUNS if x not in ("22759760", "27702609")]):
    pl, own = r.players(), r.owner(); act, ab = r.master()
    for o, p in pl.items():
        if not p['spec'].startswith('DeathKnight'): continue
        H = C.defaultdict(list); seen = C.defaultdict(list)
        for e in mpc.ref_damage_events(r, 0, end):
            s = e.get('sourceID')
            if e['type'] != 'damage' or (s != o and own.get(s) != o): continue
            g = act[s].get('gameID', 0) if s != o else 0; a = e['abilityGameID']; t = r.fs(e['timestamp'])
            seen[g, a, e.get('sourceInstance', 1)].append((t, e['targetID'], e.get('targetInstance', 0)))
            if e.get('hitType') != 2 and not e.get('overkill') and e.get('unmitigatedAmount'): H[g, a].append(e['unmitigatedAmount'])
        m = lambda g, a: S.median(H[g, a]) if len(H[g, a]) > 8 else 0
        gap = lambda g, a, top: [y - x for k, v in seen.items() if k[:2] == (g, a) for x, y in zip(sorted({q[0] for q in v}), sorted({q[0] for q in v})[1:]) if y - x < top]
        gh = m(26125, 1)
        print(rid, p['spec'], f"ghoul swing {gh:.0f}", ' '.join(f"{n} {m(g, a):.0f} = {m(g, a) / gh if gh else 0:.2f} ghoul swings" for n, g, a in (('beast swing', 217228, 1), ('Corrupted Blood', 217228, 434574), ('claw', 26125, 91776), ('weapon swing', 27893, 1))))
        print('    gaps', ' '.join(f"{n} {S.median(gap(g, a, t)):.2f}" for n, g, a, t in (('ghoul swing', 26125, 1, 4), ('claw', 26125, 91776, 12), ('beast swing', 217228, 1, 3), ('Corrupted Blood', 217228, 434574, 8), ('weapon swing', 27893, 1, 5)) if gap(g, a, t)))
        def per(g, a):
            c = C.Counter()
            for k, v in seen.items():
                if k[:2] != (g, a): continue
                b = C.defaultdict(set)
                for t, x, y in v: b[round(t * 10)].add((x, y))
                for s in b.values(): c[len(s)] += 1
            return dict(sorted(c.items()))
        for a, w in ((433895, 433895), (206930, 228645), (460501, 460501), (50842, 50842), (49998, 49998), (195182, 195182)):
            if per(27893, w): print(f"    targets {ab.get(a)} {a}: player {per(0, a)} weapon {w} {per(27893, w)}")
        last = C.defaultdict(float)
        for (g, a, i), v in seen.items():
            if g == 27893 and a != 55078: last[i] = max(last[i], max(q[0] for q in v))
        late = [q[0] - last[k[2]] for k, v in seen.items() if k[0] == 27893 and k[1] == 55078 and k[2] in last for q in v]
        if late: print(f"    weapon plague ticks {len(late)}, more than 4 s after the weapon's last hit {sum(x > 4 for x in late)}, latest {max(late):.0f} s; plague tick gap {S.median(gap(27893, 55078, 6) or [0]):.2f}")
