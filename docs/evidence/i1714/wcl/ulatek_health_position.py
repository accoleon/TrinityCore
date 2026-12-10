#!/usr/bin/env python3
"""Ula'tek (encounter 3492) on retail raid finder: Ula'tek's, Gore Rattle's and the adds' maximum and current health
and position by stage, where the raid stands, and how far the players' melee swings reach each boss, from the x/y and
hit points of Warcraft Logs v2 resource events (world coordinates x100; WCL x is world Y, y is world X). Credentials from
~/.config/wcl.env (never printed).
Usage: ulatek_health_position.py RAWDIR code#fight [...]"""
import base64, bisect, hashlib, json, math, os, statistics, sys, urllib.request
RAW = sys.argv[1]
BOSS = {257758: "Ula'tek", 259555: 'Gore Rattle', 267460: 'Venomous Heart', 264045: 'Doomscale Warden', 269200: 'Weakened Doomscale', 261874: 'Blightscale Rawling'}
_t = None
def token():
    global _t
    if _t: return _t
    env = dict(l.strip().split('=', 1) for l in open(os.path.expanduser('~/.config/wcl.env')) if '=' in l and not l.startswith('#'))
    cid, sec = env['WCL_ID'].strip('"\''), env['WCL_SECRET'].strip('"\'')
    r = urllib.request.Request('https://www.warcraftlogs.com/oauth/token', data=b'grant_type=client_credentials',
        headers={'Authorization': 'Basic ' + base64.b64encode(f'{cid}:{sec}'.encode()).decode()})
    _t = json.load(urllib.request.urlopen(r))['access_token']
    return _t
def q(query, v):
    key = hashlib.sha256(json.dumps([query, v], sort_keys=True).encode()).hexdigest()
    p = os.path.join(RAW, key + '.json')
    if os.path.exists(p): return json.load(open(p))
    r = urllib.request.Request('https://www.warcraftlogs.com/api/v2/client', data=json.dumps({'query': query, 'variables': v}).encode(),
        headers={'Authorization': 'Bearer ' + token(), 'Content-Type': 'application/json'})
    d = json.load(urllib.request.urlopen(r))
    if 'errors' in d: print('error', d['errors'], file=sys.stderr)
    json.dump(d, open(p, 'w'))
    return d
ph = q('''{worldData{encounter(id:3492){name}}}''', {})
for ref in sys.argv[2:]:
    pn = q('''query($c:String!){reportData{report(code:$c){phases{encounterID phases{id name isIntermission}}}}}''', {'c': ref.split('#')[0]})['data']['reportData']['report']['phases'] or []
    print('phases:', [p for e in pn if e['encounterID'] == 3492 for p in e['phases']])
    code, fid = ref.split('#'); fid = int(fid)
    rep = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){fights(fightIDs:$f){startTime endTime phaseTransitions{id startTime}} masterData{actors{id gameID name type subType}}}}}''', {'c': code, 'f': [fid]})['data']['reportData']['report']
    f = rep['fights'][0]
    T0 = f['startTime']
    phases = [(p['startTime'] - T0) / 1000 for p in f['phaseTransitions']] + [(f['endTime'] - T0) / 1000]
    actors = {a['id']: a for a in rep['masterData']['actors']}
    def pages(query, extra=None):
        out, start = [], T0
        for _ in range(40):
            v = {'c': code, 's': start, 'e': f['endTime']}
            v.update(extra or {})
            r = q(query, v)['data']['reportData']['report']['events']
            out += r['data']
            if not r['nextPageTimestamp']: break
            start = r['nextPageTimestamp']
        return out
    enemy = pages('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageTaken,hostilityType:Enemies,includeResources:true,limit:10000){data nextPageTimestamp}}}}''')
    friend = pages('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageTaken,hostilityType:Friendlies,includeResources:true,limit:10000){data nextPageTimestamp}}}}''')
    print(f"{ref}: {(f['endTime']-T0)/1000:.1f} s, stages start at {[round(p,1) for p in phases[:-1]]}")
    bpos = {}
    for gid, nm in BOSS.items():
        ev = [x for x in enemy if x.get('resourceActor') == 2 and actors.get(x.get('targetID'), {}).get('gameID') == gid and 'hitPoints' in x]
        ev.sort(key=lambda x: x['timestamp'])
        bpos[gid] = [(x['timestamp'], x['x'] / 100, x['y'] / 100) for x in ev if 'x' in x]
        for i in range(len(phases) - 1):
            w = [x for x in ev if phases[i] <= (x['timestamp'] - T0) / 1000 < phases[i + 1]]
            if not w: print(f"  {nm} stage {i+1}: no samples"); continue
            mx = sorted({x['maxHitPoints'] for x in w})
            print(f"  {nm} stage {i+1}: first damage taken at +{(w[0]['timestamp'] - T0) / 1000 - phases[i]:.1f} s into the stage")
            dmg = sum(x.get('amount', 0) + x.get('absorbed', 0) for x in enemy if actors.get(x.get('targetID'), {}).get('gameID') == gid and phases[i] <= (x['timestamp'] - T0) / 1000 < phases[i + 1])
            print(f"  {nm} stage {i+1} ({phases[i]:.0f}-{phases[i+1]:.0f} s): maxHitPoints {mx[:3]}{'..' if len(mx) > 3 else ''} hp {w[0]['hitPoints']} -> {w[-1]['hitPoints']} (per mille? first/last), damage taken {dmg/1e6:.1f} M,"
                  f" x {statistics.median(x['x'] for x in w)/100:.1f} y {statistics.median(x['y'] for x in w)/100:.1f} (x {min(x['x'] for x in w)/100:.1f}..{max(x['x'] for x in w)/100:.1f}, y {min(x['y'] for x in w)/100:.1f}..{max(x['y'] for x in w)/100:.1f})")
    # other NPCs that take damage, by game id
    other = {}
    for x in enemy:
        a = actors.get(x.get('targetID'), {})
        if a.get('gameID') not in BOSS:
            other.setdefault((a.get('gameID'), a.get('name')), 0)
            other[(a.get('gameID'), a.get('name'))] += x.get('amount', 0)
    print(f"  damage to other enemies: {other}")
    for i in range(len(phases) - 1):
        for role in ('Warrior', 'Rogue', 'DeathKnight', 'Paladin', 'Monk', 'DemonHunter', 'Mage', 'Warlock', 'Priest', 'Hunter', 'Evoker', 'Druid', 'Shaman'):
            pts = [(x['x'] / 100, x['y'] / 100) for x in friend if x.get('resourceActor') == 2 and 'x' in x and actors.get(x.get('targetID'), {}).get('subType') == role and phases[i] <= (x['timestamp'] - T0) / 1000 < phases[i + 1]]
            if pts:
                print(f"  stage {i+1} {role:<11}: x median {statistics.median(p[0] for p in pts):.1f} ({min(p[0] for p in pts):.1f}..{max(p[0] for p in pts):.1f}) y median {statistics.median(p[1] for p in pts):.1f} ({min(p[1] for p in pts):.1f}..{max(p[1] for p in pts):.1f}) n {len(pts)}")
    casts = pages('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:Casts,hostilityType:Friendlies,includeResources:true,limit:10000){data nextPageTimestamp}}}}''')
    where = {}
    for x in casts:
        if x.get('type') == 'cast' and 'x' in x and x.get('resourceActor', 1) == 1:
            where.setdefault(x['sourceID'], []).append((x['timestamp'], x['x'] / 100, x['y'] / 100))
    swings = pages('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageDone,hostilityType:Friendlies,abilityID:1,limit:10000){data nextPageTimestamp}}}}''')
    for gid, nm in BOSS.items():
        dist = []
        bp = bpos[gid]
        for x in swings:
            if actors.get(x.get('targetID'), {}).get('gameID') != gid or actors.get(x.get('sourceID'), {}).get('type') != 'Player': continue
            w = where.get(x.get('sourceID'))
            if not w or not bp: continue
            i = bisect.bisect_left(w, (x['timestamp'],))
            s = min((w[j] for j in (i - 1, i) if 0 <= j < len(w)), key=lambda p: abs(p[0] - x['timestamp']))
            k = bisect.bisect_left(bp, (x['timestamp'],))
            b = min((bp[j] for j in (k - 1, k) if 0 <= j < len(bp)), key=lambda p: abs(p[0] - x['timestamp']))
            if abs(s[0] - x['timestamp']) > 1500 or abs(b[0] - x['timestamp']) > 3000: continue
            dist.append(math.hypot(s[1] - b[1], s[2] - b[2]))
        if dist:
            dist.sort(); pct = lambda p: dist[min(len(dist) - 1, int(p * len(dist)))]
            print(f"  melee swings on {nm}: {len(dist)}, distance p10 {pct(0.1):.1f} p50 {pct(0.5):.1f} p90 {pct(0.9):.1f} max {dist[-1]:.1f}")
