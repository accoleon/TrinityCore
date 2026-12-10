#!/usr/bin/env python3
"""The Twin Fangs (encounter 3421) on retail raid finder: where Vexhul, Ithraz and the raid stand over the fight, from the
x/y of Warcraft Logs v2 resource events (world coordinates x100). Credentials from ~/.config/wcl.env (never printed).
Usage: twins_position.py RAWDIR code#fight [...]"""
import base64, hashlib, json, os, statistics, sys, urllib.request
RAW = sys.argv[1]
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
    json.dump(d, open(p, 'w'))
    return d
for ref in sys.argv[2:]:
    code, fid = ref.split('#'); fid = int(fid)
    rep = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){fights(fightIDs:$f){startTime endTime} masterData{actors{id gameID name type subType}}}}}''', {'c': code, 'f': [fid]})['data']['reportData']['report']
    f = rep['fights'][0]
    actors = {a['id']: a for a in rep['masterData']['actors']}
    # every damage event the raid takes or deals carries the resource actor's position
    pos = {}
    for side in ('Enemies', 'Friendlies'):
        start = f['startTime']
        for _ in range(12):
            r = q('''query($c:String!,$s:Float,$e:Float,$h:HostilityType){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageTaken,hostilityType:$h,includeResources:true,limit:10000){data nextPageTimestamp}}}}''',
                  {'c': code, 's': start, 'e': f['endTime'], 'h': side})['data']['reportData']['report']['events']
            for x in r['data']:
                if 'x' in x and x.get('resourceActor') == 2:
                    a = actors.get(x['targetID'], {})
                    t = (x['timestamp'] - f['startTime']) / 1000
                    pos.setdefault((a.get('gameID'), a.get('name'), a.get('type'), a.get('subType')), []).append((t, x['x'] / 100, x['y'] / 100))
            if not r['nextPageTimestamp']: break
            start = r['nextPageTimestamp']
    print(f"{ref}: {(f['endTime']-f['startTime'])/1000:.1f} s")
    for k, v in sorted(pos.items(), key=lambda kv: str(kv[0][1])):
        if k[2] == 'NPC' or k[0] in (257361, 257368, 264023):
            for lo, hi in ((0, 30), (30, 60), (60, 90), (90, 120), (120, 999)):
                w = [p for p in v if lo <= p[0] < hi]
                if w:
                    print(f"  {k[1]} {k[0]} t{lo}-{min(hi, 999)}: x {statistics.median(p[1] for p in w):.1f} y {statistics.median(p[2] for p in w):.1f} (n {len(w)}) x {min(p[1] for p in w):.1f}..{max(p[1] for p in w):.1f} y {min(p[2] for p in w):.1f}..{max(p[2] for p in w):.1f}")
    # the raid's spread per role
    for role in ('Warrior', 'Rogue', 'DeathKnight', 'Paladin', 'Monk', 'DemonHunter', 'Mage', 'Warlock', 'Priest', 'Hunter', 'Evoker', 'Druid', 'Shaman'):
        pts = [p for k, v in pos.items() if k[2] == 'Player' and k[3] == role for p in v if 20 <= p[0] < 40]
        if pts:
            print(f"  players {role} t20-40: x {min(p[1] for p in pts):.1f}..{max(p[1] for p in pts):.1f} median {statistics.median(p[1] for p in pts):.1f}; y {min(p[2] for p in pts):.1f}..{max(p[2] for p in pts):.1f} median {statistics.median(p[2] for p in pts):.1f}")
