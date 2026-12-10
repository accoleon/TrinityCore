#!/usr/bin/env python3
"""The Twin Fangs (encounter 3421) on retail raid finder: how far from Vexhul and Ithraz the players stand when their
melee swings (ability 1) land on them, from the source positions of Warcraft Logs v2 DamageDone events (world
coordinates x100; Vexhul and Ithraz never move): each swing takes the position of its player's nearest cast in time
(Casts events carry the caster's position) within 1.5 s. Credentials from ~/.config/wcl.env (never printed).
Usage: twins_melee_reach.py RAWDIR code#fight [...]"""
import math, statistics, sys
src = open(__file__.replace('twins_melee_reach.py', 'twins_position.py')).read()
ns = {'__name__': 'lib'}
exec(src.split('for ref in sys.argv[2:]')[0], ns)
q = ns['q']
BOSS = {257361: (691.6, -16.2), 257368: (691.3, 15.9)}   # WCL (y, x) of each twin: world (X, Y)
for ref in sys.argv[2:]:
    code, fid = ref.split('#'); fid = int(fid)
    rep = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){fights(fightIDs:$f){startTime endTime} masterData{actors{id gameID name type subType petOwner}}}}}''', {'c': code, 'f': [fid]})['data']['reportData']['report']
    f = rep['fights'][0]
    actors = {a['id']: a for a in rep['masterData']['actors']}
    def pages(query, extra=None):
        out, start = [], f['startTime']
        for _ in range(40):
            v = {'c': code, 's': start, 'e': f['endTime']}
            r = q(query, v)['data']['reportData']['report']['events']
            out += r['data']
            if not r['nextPageTimestamp']: break
            start = r['nextPageTimestamp']
        return out
    casts = pages('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:Casts,hostilityType:Friendlies,includeResources:true,limit:10000){data nextPageTimestamp}}}}''')
    where = {}
    for x in casts:
        if x.get('type') == 'cast' and 'x' in x and x.get('resourceActor', 1) == 1:
            where.setdefault(x['sourceID'], []).append((x['timestamp'], x['x'] / 100, x['y'] / 100))
    swings = pages('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageDone,hostilityType:Friendlies,abilityID:1,limit:10000){data nextPageTimestamp}}}}''')
    import bisect
    dist = {}
    for x in swings:
        t = actors.get(x.get('targetID'), {}).get('gameID')
        s = actors.get(x.get('sourceID'), {})
        w = where.get(x.get('sourceID'))
        if t not in BOSS or s.get('type') != 'Player' or not w: continue
        i = bisect.bisect_left(w, (x['timestamp'],))
        best = min((w[j] for j in (i - 1, i) if 0 <= j < len(w)), key=lambda p: abs(p[0] - x['timestamp']))
        if abs(best[0] - x['timestamp']) > 1500: continue
        bx, by = BOSS[t]
        d = math.hypot(best[2] - bx, best[1] - by)
        d2 = math.hypot(best[2] - bx, -best[1] - by)
        dist.setdefault((s['name'], s['subType'], t), []).append((d, d2))
    print(f"{ref}:")
    for (n, cls, t), v in sorted(dist.items(), key=lambda kv: -statistics.median(a for a, _ in kv[1])):
        a = sorted(p[0] for p in v); b = sorted(p[1] for p in v)
        print(f"  {n[:3]}.. {cls:<12} on {t}: swings {len(v):4d} distance (x=Y) median {statistics.median(a):5.1f} max {a[-1]:5.1f} min {a[0]:5.1f}"
              f" | (x=-Y) median {statistics.median(b):5.1f} max {b[-1]:5.1f}")
    allv = sorted(a for v in dist.values() for a, _ in v)
    if allv:
        pct = lambda p: allv[min(len(allv) - 1, int(p * len(allv)))]
        print(f"  all swings {len(allv)}: distance p10 {pct(0.10):.1f} p50 {pct(0.50):.1f} p90 {pct(0.90):.1f} p99 {pct(0.99):.1f} max {allv[-1]:.1f}")
