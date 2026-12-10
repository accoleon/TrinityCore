#!/usr/bin/env python3
"""Sszorak (encounter 3420) on retail raid finder: how far from Sszorak the players stand when their melee swings (ability 1)
land on him, from Warcraft Logs v2 positions (world coordinates x100, both in the log's own frame): the swinging player at
its nearest cast within 1.5 s (Casts events carry the caster's position), Sszorak at his nearest resource event within 1 s
(the raid's damage to him carries his position). Credentials from ~/.config/wcl.env (never printed).
Usage: sszorak_melee_reach.py RAWDIR code#fight [...]"""
import bisect, math, statistics, sys
src = open(__file__.replace('sszorak_melee_reach.py', 'sszorak_position.py')).read()
ns = {'__name__': 'lib'}
exec(src.split('for ref in sys.argv[2:]')[0], ns)
q = ns['q']
BOSS = 257347
allv = []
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
    hits = pages('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageTaken,hostilityType:Enemies,includeResources:true,limit:10000){data nextPageTimestamp}}}}''')
    boss = sorted((x['timestamp'], x['x'] / 100, x['y'] / 100) for x in hits
                  if 'x' in x and x.get('resourceActor') == 2 and actors.get(x.get('targetID'), {}).get('gameID') == BOSS)
    swings = [x for x in hits if x.get('abilityGameID') == 1 and actors.get(x.get('targetID'), {}).get('gameID') == BOSS]
    def near(track, t, lim):
        i = bisect.bisect_left(track, (t,))
        c = [track[j] for j in (i - 1, i) if 0 <= j < len(track)]
        if not c: return None
        b = min(c, key=lambda p: abs(p[0] - t))
        return b if abs(b[0] - t) <= lim else None
    dist = {}
    for x in swings:
        s = actors.get(x.get('sourceID'), {})
        if s.get('type') != 'Player' or x.get('sourceID') not in where: continue
        p = near(where[x['sourceID']], x['timestamp'], 1500)
        b = near(boss, x['timestamp'], 1000)
        if not p or not b: continue
        dist.setdefault((s['name'], s['subType']), []).append(math.hypot(p[1] - b[1], p[2] - b[2]))
    print(f"{ref}:")
    for (n, cls), v in sorted(dist.items(), key=lambda kv: -statistics.median(kv[1])):
        v = sorted(v)
        print(f"  {n[:3]}.. {cls:<12}: swings {len(v):4d} distance median {statistics.median(v):5.1f} min {v[0]:5.1f} max {v[-1]:5.1f}")
        allv += v
allv.sort()
if allv:
    pct = lambda p: allv[min(len(allv) - 1, int(p * len(allv)))]
    print(f"all swings {len(allv)}: distance p10 {pct(0.10):.1f} p50 {pct(0.50):.1f} p90 {pct(0.90):.1f} p99 {pct(0.99):.1f} max {allv[-1]:.1f}")
