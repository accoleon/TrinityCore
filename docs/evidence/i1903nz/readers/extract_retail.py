"""The pooled retail runs (../../i1903al/recon.py) and more-runs.txt (Warcraft Logs cache; --live fetches what it lacks) as one list of enemy units.
Usage: extract_retail.py OUT.json
unit: {run, level, side, entry, key, casts [[t, spell, 'begin'|'cast', target, x, y]], ints [[t, kick, spell]], hits [[t, spell, tick, target, unmitigated, amount, absorbed, hitType]],
 cc [[t, spell]], taken [first, last], pos [[t, x, y, hp]] (24 runs only), maxhp}; run: {level, code, tank, t0}. Times are seconds from the fight's start."""
import collections as C, json, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'i1903al')); import recon
client = lambda offline: recon.wcllib.GuardedWcl(recon.CACHE, offline=offline, reserve=300, wait=False, log=lambda m: print(m, file=sys.stderr))
OFF, LIVE = client(True), client('--live' not in sys.argv)
MORE = [(int(k), *v.split('#')) for k, v in (r.split() for r in open(Path(__file__).with_name('more-runs.txt')))]
RUNS, UNITS = [], []
for lev, code, fight in recon.runs() + [(k, c, int(f)) for k, c, f in MORE if c not in {r[1] for r in recon.runs()}]:
    w = LIVE if any(code == m[1] for m in MORE) else OFF
    parts = ['meta', 'casts', 'damage', 'interrupts']
    rep = recon.load(w, code, fight, False, parts)
    for p in ('debuffs', 'hits'):
        try: rep[p] = recon.load(w, code, fight, False, (p,))[p]
        except Exception as x: rep[p] = []; print('no', p, code, lev, x, file=sys.stderr)
    act = {a['id']: a for a in rep['meta']['masterData']['actors']}; f = rep['meta']['fights'][0]; t0 = f['startTime']; U = {}
    def u(i, inst):
        a = act.get(i)
        if not a or not a.get('gameID') or a.get('petOwner'): return None
        return U.setdefault((i, inst or 1), dict(run=len(RUNS), level=lev, side='retail', entry=a['gameID'], name=a['name'], key=f'{i}.{inst or 1}', casts=[], ints=[], hits=[], cc=[], taken=[None, None], pos=[], maxhp=0))
    T = lambda e: round((e['timestamp'] - t0) / 1000, 3)
    for e in rep['casts']:
        q = u(e.get('sourceID'), e.get('sourceInstance'))
        if not q: continue
        x = recon.pos(e) if 'x' in e and e.get('resourceActor', 1) == 1 else (None, None)
        q['casts'].append([T(e), e['abilityGameID'], 'begin' if e['type'] == 'begincast' else e['type'], e.get('targetID'), *x])
        if e.get('resourceActor', 1) == 1: q['maxhp'] = max(q['maxhp'], e.get('maxHitPoints') or 0)
    for e in rep['interrupts']:
        q = u(e.get('targetID'), e.get('targetInstance'))
        if q: q['ints'].append([T(e), e['abilityGameID'], e.get('extraAbilityGameID')])
    sw = C.Counter()
    for e in rep['damage']:
        if e.get('type') != 'damage': continue
        q = u(e.get('sourceID'), e.get('sourceInstance'))
        if not q: continue
        q['hits'].append([T(e), e['abilityGameID'], int(bool(e.get('tick'))), e['targetID'] if e['targetID'] not in act else -e['targetID'], e.get('unmitigatedAmount', 0), e.get('amount', 0), e.get('absorbed', 0), e.get('hitType')])
        if e['abilityGameID'] == 1 and e['targetID'] not in act: sw[e['targetID']] += 1
    for e in rep['debuffs']:
        q = u(e.get('targetID'), e.get('targetInstance'))
        if q: q['cc'].append([T(e), e['abilityGameID']])
    for e in rep['hits']:
        q = u(e.get('targetID'), e.get('targetInstance'))
        if not q: continue
        t = T(e); q['taken'] = [t if q['taken'][0] is None else q['taken'][0], t]
        if 'x' in e and e.get('resourceActor') == 2:
            q['maxhp'] = max(q['maxhp'], e.get('maxHitPoints') or 0)
            if not q['pos'] or t - q['pos'][-1][0] >= .25: q['pos'].append([t, *recon.pos(e), round(e.get('hitPoints', 0) / max(1, e.get('maxHitPoints') or 1), 3)])
    RUNS.append(dict(level=lev, code=code, tank=sw.most_common(1)[0][0], hits=bool(rep['hits']), dur=round((f['endTime'] - t0) / 1000)))
    UNITS += U.values()
print('points', LIVE.snap)
json.dump(dict(runs=RUNS, units=UNITS), open(sys.argv[1], 'w')); print(len(RUNS), len(UNITS))
