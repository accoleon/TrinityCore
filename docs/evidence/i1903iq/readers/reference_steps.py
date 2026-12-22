"""reference_steps.py IK_READERS_DIR: every Toxic Spores 1234846 application at The Hoardmonger in the reference Rq8vjW6TXLaMwYPA#1, one line each: seconds after Spoiled Supplies 1234233, seconds to the next Ravenous Bellow hit,
who, stacks held after it, the member's speed and distance walked in the last 1.5 s, the distance to the boss, the boss's facing against the tank and against each other member, what the tank was hit by within 1 s, its health.
Then each run of spores: from the first stack to its end, what ended it (Warcraft Logs dispel events, else the 12 s), ticks taken, healing received by the bearer meanwhile, health at the bellow.
Run with uv run -q --with 'click>=8.5,<9' --with rich --with zstandard python."""
import sys, math, bisect, collections as C, statistics as st
sys.path.insert(0, sys.argv[1]); import ref_hits as X
r = X.mpc.resolve_ref('26582959', X.mpc.WclCache(X.mpc.runtime_root() / 'cache' / 'warcraftlogs')); pl = r.players(); nm = {k: v['spec'].split('-')[1][:6] for k, v in pl.items()}; a, b = 270, 507
tank = next(k for k, v in pl.items() if v['role'] == 'tank'); P = r.positions(); fs = r.fs
ev = lambda t, side: r.events(t, side, a, b, check=False)
dt = [e for e in ev('DamageTaken', 'Friendlies') if e['type'] == 'damage']; ec = ev('Casts', 'Enemies'); actor = {x['id']: x for x in getattr(r, 'actors', [])} if hasattr(r, 'actors') else {}
boss = C.Counter(f"{e['sourceID']}.{e.get('sourceInstance', 0)}" for e in ec if e.get('abilityGameID') in (1234233, 1234021, 1234681)).most_common(1); print('boss actor', boss, 'casts', C.Counter(e['abilityGameID'] for e in ec if e['type'] == 'cast'))
bk = boss[0][0]; print('position rows of the boss', len(P.get(bk, [])), 'keys', [k for k in P if k.startswith(bk.split('.')[0] + '.')])
def at(k, t):
    v = P.get(k, []); i = bisect.bisect(v, [t]);
    if not v: return None
    l = v[max(i - 1, 0)]; n = v[min(i, len(v) - 1)]
    if n[0] == l[0]: return l[1], l[2], l[3], t - l[0]
    q = min(max((t - l[0]) / (n[0] - l[0]), 0), 1); return l[1] + (n[1] - l[1]) * q, l[2] + (n[2] - l[2]) * q, l[3], min(t - l[0], n[0] - t)
def hp(k, t):
    v = P.get(f'{k}.0', []); i = bisect.bisect(v, [t]) - 1; return v[i][4] / v[i][5] if i >= 0 else 1
bel = []; [bel.append(fs(e['timestamp'])) for e in dt if e.get('abilityGameID') in (1234681, 1235125) and not e.get('tick') and (not bel or fs(e['timestamp']) - bel[-1] > 15)]
sup = [fs(e['timestamp']) for e in ec if e['type'] == 'cast' and e['abilityGameID'] == 1234233]; print('bellows', [round(x - a, 1) for x in bel], 'supplies', [round(x - a, 1) for x in sup])
for s in (1234021, 1234233, 1234681, 1235125): print('enemy cast', s, [(e['type'][:5], round(fs(e['timestamp']) - a, 1)) for e in ec if e['abilityGameID'] == s][:40])
swing = [(fs(e['timestamp']), e['abilityGameID'], e.get('amount', 0), e.get('hitType')) for e in dt if e.get('targetID') == tank]
print('spells on the tank', C.Counter(x[1] for x in swing).most_common(15)); print('cone (tank only or others too)', C.Counter((e['abilityGameID'], nm.get(e['targetID'])) for e in dt).most_common(60))
deb = [e for e in ev('Debuffs', 'Friendlies') if e.get('abilityGameID') == 1234846]; dis = [(fs(e['timestamp']), e.get('sourceID'), e.get('abilityGameID'), e.get('targetID'), e.get('extraAbilityGameID')) for e in ev('Dispels', 'Friendlies')]
print('dispels', [(round(t - a, 1), nm.get(s, s), sp, nm.get(tg, tg), x) for t, s, sp, tg, x in dis])
ap = [(fs(e['timestamp']), e['targetID'], e['type'], e.get('stack', 1)) for e in deb]; held = {}; runs = []
ang = lambda f, bx, by, x, y: abs((math.degrees(math.atan2(y - by, x - bx) - f) + 180) % 360 - 180)
if '-v' in sys.argv: print(ap)
for t, m, k, n in ap:
    if k == 'removedebuff':
        if m in held: runs.append((*held.pop(m), t))
        continue
    s = max((x for x in sup if x < t), default=None); nb = next((x for x in bel if x > t), None)
    if m not in held: held[m] = [m, t, 0]
    held[m][2] = n if k == 'applydebuffstack' else max(held[m][2], 1)
    q, q0, B = at(f'{m}.0', t), at(f'{m}.0', t - 1.5), at(bk, t); T = at(f'{tank}.0', t); B0 = at(bk, t - 1.5)
    hits = [(round(x - t, 1), sp) for x, sp, am, h in swing if abs(x - t) < 1 and sp in (1, 1234021, 1235405, 1234846)][:5]
    print(f"{t - a:6.1f} supplies+{t - s if s else -1:5.1f} bellow-{nb - t if nb else -1:5.1f} {nm[m]:6s} {k[:12]:12s} stack {n} walked {math.dist(q[:2], q0[:2]):4.1f} yd, from the boss {math.dist(q[:2], B[:2]):4.1f}, boss walked {math.dist(B[:2], B0[:2]):4.1f} (row {B[3]:.1f} s), boss facing off: tank {ang(B[2], *B[:2], *T[:2]):3.0f}, " + ' '.join(f"{nm[o]} {ang(B[2], *B[:2], *at(f'{o}.0', t)[:2]):3.0f}/{math.dist(at(f'{o}.0', t)[:2], B[:2]):.0f}yd" for o in pl if o != tank) + f" | hp {hp(m, t):.2f} | on the tank {hits}")
heal = [(fs(e['timestamp']), e.get('sourceID'), e.get('abilityGameID'), e.get('targetID'), e.get('amount', 0) + e.get('absorbed', 0)) for e in ev('Healing', 'Friendlies') if e['type'] in ('heal', 'absorbed')]; mx = {m: X.med([q[5] for q in P[f'{m}.0'] if q[5]]) for m in pl}
print('\nruns of spores')
for m, t0, n, t1 in runs:
    d = [(nm.get(s, s), sp, round(t - t0, 1)) for t, s, sp, tg, x in dis if tg == m and x == 1234846 and abs(t - t1) < .3]; tk = [e for e in dt if e['targetID'] == m and e['abilityGameID'] == 1234846 and t0 < fs(e['timestamp']) <= t1 + .1]; nb = next((x for x in bel if x > t0), None)
    h = C.Counter()
    for t, s, sp, tg, am in heal:
        if tg == m and t0 < t < t1: h[nm.get(s, s)] += am / mx[m]
    print(f"{nm[m]:6s} {t0 - a:6.1f} to {t1 - a:6.1f} ({t1 - t0:4.1f} s) stacks {n} ended by {d or 'its time'}; ticks {len(tk)} took {sum(e.get('amount', 0) for e in tk) / mx[m]:.2f} absorbed {sum(e.get('absorbed', 0) for e in tk) / mx[m]:.2f} of its health; ended {nb - t1 if nb else 0:5.1f} s before the bellow; health {hp(m, t0):.2f} -> {hp(m, t1):.2f}; healed by " + ', '.join(f'{k} {v:.2f}' for k, v in h.most_common(4)))
print('\nhealth at the bellow, just before the hit:'); [print(f"  {x - a:6.1f} " + ', '.join(f"{nm[m]} {hp(m, x - .1):.2f}" for m in pl)) for x in bel]
