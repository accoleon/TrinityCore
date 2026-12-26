"""One line a key for the way The Hoardmonger -> Sentinel of Winter and the way before it: seconds, fight, damage a second, creatures at once, deaths.
way.py ARCHIVE@PARTY[,PARTY] ...   (run with uv: click, rich); a way with + did not reach its end."""
import sys, statistics as S
import split as P
def line(side, damage, dead, name, a, z, end):
    fight = [s for s in range(int(a), min(int(z), side.n)) if side.fight[s]]; n = sum(len(side.alive[s]) for s in fight); f = len(fight) or 1
    amount = sum(x.amount for x in damage if a <= x.t < z and int(x.t) < side.n and side.fight[int(x.t)])
    return dict(sec=z-a, fight=len(fight), rate=amount/f/1e6, n=n/f, dead=sum(a <= t < z for t, _ in dead), whole=end)
ways = [('to The Hoardmonger', 0, 3207), ('to the Sentinel', 3207, 3208)]; got = {w[0]: [] for w in ways}; logs = set()
def rows(side, damage, dead):
    b = side.boss
    for name, a, z in ways:
        if a and a not in b: continue
        yield name, line(side, damage, dead, name, b[a][1] if a else 0, b[z][0] if z in b else side.n, z in b)
def show(label, name, r): print(f"{label:16s} {name:19s} {r['sec']:5.0f}{' ' if r['whole'] else '+'} s, fight {r['fight']:4d} s, {r['rate']:5.2f}M/s, {r['n']:4.1f} creatures, {r['dead']} deaths")
for a in sys.argv[1:]:
    path, ps = a.split('@')
    for p in ps.split(','):
        db, k, r, side, track, dead, rest = P.key(path, p); run = (k.route or '').replace('log-', '')
        if run.isdigit() and run not in logs:
            logs.add(run); lay, _, d, s, L = P.log(run)
            for name, x in rows(s, d, [y for v in L['dead'].values() for y in v]): show('log '+run, name, x)
        for name, x in rows(side, r.damage, dead): show(p, name, x); got[name].append(x)
for name, rs in got.items():
    w = [x for x in rs if x['whole']]
    if w: print(f"median {name}: {S.median(x['sec'] for x in w):.0f} s, {S.median(x['n'] for x in w):.1f} creatures ({len(w)} of {len(rs)} keys reached its end); deaths a key {sum(x['dead'] for x in rs)/len(rs):.1f}")
