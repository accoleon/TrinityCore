#!/usr/bin/env python3
"""The Coiled Altar (encounter 3429) on retail raid finder: for each ability the raid takes damage from, its source NPC,
hits, players hit, mean hit and first/last times; the bosses' melee swing interval and hit size. Credentials from
~/.config/wcl.env (never printed).
Usage: coiled_sources.py RAWDIR code#fight [...]"""
import base64, bisect, hashlib, json, math, os, statistics, sys, urllib.request
RAW = sys.argv[1]
BOSS = {257911: "Zul'jan", 259854: 'Hex Lord Malacrass'}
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

for ref in sys.argv[2:]:
    code, fid = ref.split('#'); fid = int(fid)
    rep = q("""query($c:String!,$f:[Int]!){reportData{report(code:$c){fights(fightIDs:$f){startTime endTime} masterData{actors{id gameID name type subType} abilities{gameID name}}}}}""", {'c': code, 'f': [fid]})['data']['reportData']['report']
    f = rep['fights'][0]; T0 = f['startTime']
    actors = {a['id']: a for a in rep['masterData']['actors']}
    names = {a['gameID']: a['name'] for a in rep['masterData']['abilities']}
    ev, start = [], T0
    for _ in range(40):
        r = q("""query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageTaken,hostilityType:Friendlies,limit:10000){data nextPageTimestamp}}}}""", {'c': code, 's': start, 'e': f['endTime']})['data']['reportData']['report']['events']
        ev += r['data']
        if not r['nextPageTimestamp']: break
        start = r['nextPageTimestamp']
    print(f"{ref}: {(f['endTime']-T0)/1000:.1f} s")
    by = {}
    for x in ev:
        if x.get('type') != 'damage': continue
        s = actors.get(x.get('sourceID'), {})
        if s.get('type') == 'Player' or s.get('type') == 'Pet': continue
        k = (x['abilityGameID'], s.get('gameID'), s.get('name'))
        by.setdefault(k, []).append(x)
    for k, v in sorted(by.items(), key=lambda kv: -sum(x.get('amount', 0) + x.get('absorbed', 0) for x in kv[1])):
        tot = sum(x.get('amount', 0) + x.get('absorbed', 0) for x in v)
        ts = sorted(round((x['timestamp'] - T0) / 1000, 1) for x in v)
        tg = len({x.get('targetID') for x in v})
        tick = sum(1 for x in v if x.get('tick'))
        print(f"  {k[0]:>8} {names.get(k[0], ''):<28} from {k[2]} {k[1]}: {tot/1e6:6.1f} M, hits {len(v)} (ticks {tick}), players {tg}, mean {tot/len(v)/1e3:.0f} k, times {ts[0]}..{ts[-1]}")
    for gid in (257911, 259854):
        sw = sorted(x['timestamp'] for x in ev if x.get('abilityGameID') == 1 and actors.get(x.get('sourceID'), {}).get('gameID') == gid)
        if len(sw) > 2:
            gaps = sorted(b - a for a, b in zip(sw, sw[1:]) if b - a < 6000)
            print(f"  melee of {gid}: {len(sw)} hits, swing interval median {gaps[len(gaps)//2]/1000:.2f} s")
