"""volleyback.py: how long after a Poison Spear Volley's landing (begin + 3 s) the players of the stored logs are back within the reach of the circle they left."""
from logbase import *
back = []; early = 0; n = 0
for run in RUNS:
    try: L = Log(run); ev = L.ev('Casts', 'Enemies', None, None)
    except Exception as x: print(run, 'not read', repr(x)[:80]); continue
    end = [L.t(e) for e in ev if e.get('abilityGameID') == 1246986 and e['type'] == 'cast']
    mine = []
    for b in [L.t(e) for e in ev if e.get('abilityGameID') == 1246986 and e['type'] == 'begincast']:
        if not any(0 < x - b < 4 for x in end): continue
        for g in L.pl:
            s, q = L.at(g, b), L.at(g, b + 3)
            if not s or not q or math.dist(s, q) < 5.5: continue
            n += 1
            r = next((k / 10 for k in range(0, 101) if (p := L.at(g, b + 3 + k / 10)) and math.dist(p, s) < 5.5), None)
            if r is not None: mine.append(r)
    back += mine; mine.sort(); print(run, len(mine), 'back; least, median', mine[:1], mine[len(mine) // 2:len(mine) // 2 + 1])
back.sort(); print('left their circle', n, 'back within 10 s', len(back), 'p1 p10 p25 median', [back[int(len(back) * p)] for p in (.01, .1, .25, .5)])
