"""volleylogs.py: every Poison Spear Volley of the stored logs: warning, place of each player at the begin and at the strike (begin + 3 s), when each left its own circle, hits."""
from logbase import *
rows, casts, hits, dur = [], 0, 0, []
for run in RUNS:
    try: L = Log(run); begin = [L.t(e) for e in L.ev('Casts', 'Enemies', None, None) if e.get('abilityGameID') == 1246986 and e['type'] == 'begincast']
    except Exception as x: print(run, 'not read', repr(x)[:100]); continue
    end = [L.t(e) for e in L.ev('Casts', 'Enemies', None, None) if e.get('abilityGameID') == 1246986 and e['type'] == 'cast']
    taken = [e for e in L.ev('DamageTaken', 'Friendlies', None, None) if e.get('abilityGameID') == 1247030 and e.get('targetID') in L.pl]
    hits += len(taken); casts += len(begin); mine = []
    for b in begin:
        e = next((x for x in end if 0 < x - b < 4), None)
        if e: dur.append(e - b)
        else: continue
        spot = {g: L.at(g, b) for g in L.pl}
        for g in L.pl:
            q = L.at(g, b + 3)
            if not q or not spot[g]: continue
            left = next((s / 10 for s in range(1, 31) if (p := L.at(g, b + s / 10)) and math.dist(p, spot[g]) > 5.5), None)
            near = min(math.dist(q, p) for p in spot.values() if p) - 5.5
            goes = math.dist(q, spot[g]); mine.append((near, L.spec(g), goes, left, run, round(b)))
    rows += mine; m = sorted(x[0] for x in mine)
    print(run, 'casts', len(begin), 'finished', sum(any(0 < x - b < 4 for x in end) for b in begin), 'hits', len(taken), 'read', len(m), 'edge least/median', *(f'{m[i]:.1f}' for i in ((0, len(m) // 2) if m else ())))
    for e in taken: print('   HIT', round(L.t(e), 1), L.spec(e['targetID']), 'unmitigated', e.get('unmitigatedAmount'), 'amount', e.get('amount'), 'absorbed', e.get('absorbed'), 'max', e.get('maxHitPoints'))
print('casts', casts, 'hits', hits, 'cast seconds', f'{min(dur):.2f}-{max(dur):.2f}' if dur else '-')
by = collections.defaultdict(list)
for r in rows: by[r[1]].append(r)
for w, v in sorted(by.items()):
    e = sorted(x[0] for x in v); g = sorted(x[2] for x in v); s = sorted(x[3] for x in v if x[3] is not None)
    print(f'{w}: {len(v)} read, edge least {e[0]:.1f} p10 {e[len(e)//10]:.1f} median {e[len(e)//2]:.1f}, read inside {sum(x < 0 for x in e)}; goes median {g[len(g)//2]:.1f} yd; out of its own circle {len(s)} of {len(v)}, median after {s[len(s)//2] if s else 0:.1f} s')
