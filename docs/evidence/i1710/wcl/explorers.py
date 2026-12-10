#!/usr/bin/env python3
"""The Lost Explorers (encounter 3497) on retail raid finder: per-explorer damage taken, max health and the
health of each explorer over the fight, from Warcraft Logs v2. Credentials from ~/.config/wcl.env (never printed).
Usage: explorers.py RAWDIR code#fight [...]"""
import base64, hashlib, json, os, sys, urllib.request
RAW = sys.argv[1]
os.makedirs(RAW, exist_ok=True)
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
EXPL = {261835: 'Nema', 261843: 'Epu', 261848: 'Gebbo'}
for ref in sys.argv[2:]:
    code, fid = ref.split('#'); fid = int(fid)
    d = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){fights(fightIDs:$f){id encounterID difficulty size kill startTime endTime fightPercentage enemyNPCs{id gameID}}
      masterData{actors(type:"NPC"){id gameID name}}
      table(fightIDs:$f, dataType:DamageTaken, hostilityType:Enemies)}}}''', {'c': code, 'f': [fid]})
    rep = d['data']['reportData']['report']
    f = rep['fights'][0]
    print(f"{ref}: encounter {f['encounterID']} difficulty {f['difficulty']} size {f['size']} kill {f['kill']} duration {(f['endTime']-f['startTime'])/1000:.1f} s")
    ents = rep['table']['data']['entries']
    for e in ents:
        if e.get('guid') in EXPL:
            print(f"  damage taken {EXPL[e['guid']]} {e['guid']}: {e['total']}")
    ids = {a['id']: a['gameID'] for a in rep['masterData']['actors'] if a['gameID'] in EXPL}
    # health samples of each explorer across the fight
    samples = {}
    for aid, gid in ids.items():
        ev = []
        start = f['startTime']
        for _ in range(6):
            r = q('''query($c:String!,$s:Float,$e:Float,$x:String){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageTaken,hostilityType:Enemies,includeResources:true,limit:10000,filterExpression:$x){data nextPageTimestamp}}}}''',
                  {'c': code, 's': start, 'e': f['endTime'], 'x': f'target.id = {gid}'})
            evs = r['data']['reportData']['report']['events']
            ev += [x for x in evs['data'] if x.get('resourceActor') == 2 and 'hitPoints' in x]
            if not evs['nextPageTimestamp']: break
            start = evs['nextPageTimestamp']
        samples[gid] = ev
        if ev:
            print(f"  {EXPL[gid]}: maxHitPoints {ev[0]['maxHitPoints']} first {ev[0]['hitPoints']}% t+{(ev[0]['timestamp']-f['startTime'])/1000:.1f} last {ev[-1]['hitPoints']} t+{(ev[-1]['timestamp']-f['startTime'])/1000:.1f} events {len(ev)}")
    # do the three explorers' health percentages track each other (one shared pool)?
    for t in (0.25, 0.5, 0.75):
        ts = f['startTime'] + t * (f['endTime'] - f['startTime'])
        row = []
        for gid, ev in samples.items():
            near = min(ev, key=lambda x: abs(x['timestamp'] - ts)) if ev else None
            row.append(f"{EXPL[gid]}={near['hitPoints']}@{(near['timestamp']-f['startTime'])/1000:.1f}s" if near else f"{EXPL[gid]}=-")
        print(f"  at {int(t*100)}% of the fight: " + ' '.join(row))
