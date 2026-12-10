#!/usr/bin/env python3
"""The logged combatant stats (primary stats, attack power, ratings) of named players at a fight's start, from Warcraft Logs
CombatantInfo events. Usage: wclprimary.py RAWDIR CODE:FIGHT:NAME... (NAME * = every player)"""
import json, os, sys
raw = sys.argv[1]
import base64, hashlib, urllib.request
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
    p = os.path.join(raw, key + '.json')
    if os.path.exists(p): return json.load(open(p))
    r = urllib.request.Request('https://www.warcraftlogs.com/api/v2/client', data=json.dumps({'query': query, 'variables': v}).encode(),
        headers={'Authorization': 'Bearer ' + token(), 'Content-Type': 'application/json'})
    d = json.load(urllib.request.urlopen(r))
    json.dump(d, open(p, 'w'))
    return d
for arg in sys.argv[2:]:
    code, fid, name = arg.split(':')
    rep = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){masterData{actors(type:"Player"){id name}}
      events(fightIDs:$f, dataType:CombatantInfo, limit:100){data}}}}''', {'c': code, 'f': [int(fid)]})['data']['reportData']['report']
    names = {a['id']: a['name'] for a in rep['masterData']['actors']}
    ids = {i for i, n in names.items() if n == name or name == '*'}
    for ev in rep['events']['data']:
        if ev.get('sourceID') in ids:
            keys = ('strength', 'agility', 'intellect', 'stamina', 'attackPower', 'spellPower', 'critMelee', 'hasteMelee', 'mastery', 'versatilityDamageDone')
            print(f"{names[ev['sourceID']]} spec {ev.get('specID')} {code}#{fid}: " + ' '.join(f"{k} {ev.get(k)}" for k in keys))
