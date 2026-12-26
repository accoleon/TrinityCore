"""squalllogs.py: every Raging Squall 1235623 of the stored logs: cast time, when the impacts strike (1235635) after the begin, whether the players hit stood at a spot taken at the begin, how far and how soon every
player moves, who stands still, and how far each is from the nearest begin place at the strike. Reads the game's yards."""
from logbase import *
CAST, HIT = 1235623, 1235635
R_HIT = 5.5
rows, dur, late, spots_err = [], [], [], collections.defaultdict(list); casts = hits = 0; gaps = []
for run in RUNS:
    try: L = Log(run); ev = L.ev('Casts', 'Enemies', None, None)
    except Exception as x: print(run, 'not read', repr(x)[:100]); continue
    begin = [L.t(e) for e in ev if e.get('abilityGameID') == CAST and e['type'] == 'begincast']; end = [L.t(e) for e in ev if e.get('abilityGameID') == CAST and e['type'] == 'cast']
    imp = [L.t(e) for e in ev if e.get('abilityGameID') == HIT and e['type'] == 'cast']
    taken = [e for e in L.ev('DamageTaken', 'Friendlies', None, None) if e.get('abilityGameID') == HIT and e.get('targetID') in L.pl]
    casts += len(begin); hits += len(taken); mine = []; per = []
    gaps += [round(b - a) for a, b in zip(begin, begin[1:])]
    for b in begin:
        e = next((x for x in end if 0 <= x - b < 6), None)
        if e is None: continue
        dur.append(e - b); per.append(sum(0 <= x - e < 1 for x in imp)); late += [x - e for x in imp if 0 <= x - e < 3]
        spot = {g: L.at(g, b) for g in L.pl}
        for g in L.pl:
            q = L.at(g, e)
            if not q or not spot[g]: continue
            left = next((s / 10 for s in range(1, int((e - b) * 10) + 1) if (p := L.at(g, b + s / 10)) and math.dist(p, spot[g]) > R_HIT), None)
            first = next((s / 10 for s in range(1, int((e - b) * 10) + 1) if (p := L.at(g, b + s / 10)) and math.dist(p, spot[g]) > 1), None)
            near = min(math.dist(q, p) for p in spot.values() if p)
            mine.append((near, L.spec(g), math.dist(q, spot[g]), left, first, run, round(b, 1)))
    rows += mine
    print(run, 'casts', len(begin), 'finished', len(per), 'impacts a cast', sorted(per), 'players', len(L.pl), 'hits', len(taken))
    for e in taken:
        t = L.t(e); b = max((x for x in begin if x <= t), default=None); g = e['targetID']
        if b is None: continue
        q = L.at(g, t); line = []
        for off in (0, .5, 1, 1.5, 2, 2.5, 3):
            d = sorted(math.dist(q, p) for p in (L.at(h, b + off) for h in L.pl) if p) if q else []
            line.append(f'{off:.1f}s:' + '/'.join(f'{x:.1f}' for x in d[:2]))
        print('   HIT', round(t, 1), L.spec(g), 'after begin', round(t - b, 2), 'amount', e.get('amount'), 'absorbed', e.get('absorbed'), 'max', e.get('maxHitPoints'), 'nearest places at begin+', *line)
print('casts', casts, 'hits', hits, 'cast seconds', f'{min(dur):.2f}-{max(dur):.2f}' if dur else '-', 'impact after the end', f'{min(late):.2f}-{max(late):.2f} n {len(late)}' if late else 'no impact cast in the logs', 'between casts', collections.Counter(gaps).most_common(8))
by = collections.defaultdict(list)
for r in rows: by[r[1]].append(r)
by['all'] = rows
for w, v in sorted(by.items()):
    e = sorted(x[0] for x in v); g = sorted(x[2] for x in v); s = sorted(x[3] for x in v if x[3] is not None); f = sorted(x[4] for x in v if x[4] is not None); n = len(v)
    print(f'{w}: {n} read; nearest begin place at the end: least {e[0]:.1f} p10 {e[n//10]:.1f} median {e[n//2]:.1f}, within {R_HIT} yd {sum(x < R_HIT for x in e)}; goes median {g[n//2]:.1f} p90 {g[n*9//10]:.1f}; moves 1 yd: {len(f)}, median {f[len(f)//2] if f else 0:.1f} s p90 {f[len(f)*9//10] if f else 0:.1f}; leaves its own spot {len(s)}, median {s[len(s)//2] if s else 0:.1f} s; stands (under 1 yd) {sum(x < 1 for x in g)}')
