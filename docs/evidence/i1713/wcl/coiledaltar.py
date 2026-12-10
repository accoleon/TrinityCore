#!/usr/bin/env python3
"""The Coiled Altar (encounter 3429) on retail raid finder (Warcraft Logs difficulty 1), from Warcraft Logs v2: the kill
durations, then for the kills nearest the median: the raid's damage done by target (where the damage goes), damage taken
by ability, deaths with the killing ability, the enemies' cast timeline and the phase boundaries. Credentials from
~/.config/wcl.env (never printed).
Usage: coiledaltar.py RAWDIR [N]"""
import base64, hashlib, json, os, statistics, sys, urllib.request
RAW = sys.argv[1]
N = int(sys.argv[2]) if len(sys.argv) > 2 else 10
ENC = 3429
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
    if 'errors' in d: print('error', d['errors'], file=sys.stderr)
    json.dump(d, open(p, 'w'))
    return d
codes = set()
for page in (1, 2, 3):
    d = q('''query($p:Int){worldData{encounter(id:%d){characterRankings(difficulty:1, metric:dps, page:$p)}}}''' % ENC, {'p': page})
    cr = d['data']['worldData']['encounter']['characterRankings']
    codes.update(x['report']['code'] for x in cr.get('rankings', []))
    if not cr.get('hasMorePages'): break
kills, seen = [], set()
for code in sorted(codes):
    rep = q('''query($c:String!){reportData{report(code:$c){startTime fights{id encounterID difficulty kill startTime endTime}}}}''', {'c': code})['data']['reportData']['report']
    for f in rep['fights']:
        if f['encounterID'] == ENC and f['kill'] and f['difficulty'] == 1:
            k = round((rep['startTime'] + f['startTime']) / 10000)
            if k not in seen:
                seen.add(k)
                kills.append((f['endTime'] - f['startTime'], code, f['id']))
kills.sort()
print(f"raid finder kills read: {len(kills)} from {len(codes)} reports; median {kills[len(kills)//2][0]/1000:.1f} s, range {kills[0][0]/1000:.0f}-{kills[-1][0]/1000:.0f} s")
mid = len(kills) // 2
pick = kills[max(0, mid - N // 2): mid + (N - N // 2)]
taken, done, names = {}, {}, {}
for _, code, fid in pick:
    d = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){fights(fightIDs:$f){id size kill startTime endTime phaseTransitions{id startTime}}
      dt: table(fightIDs:$f, dataType:DamageTaken, hostilityType:Friendlies, viewBy:Ability)
      dd: table(fightIDs:$f, dataType:DamageDone, hostilityType:Friendlies, viewBy:Target)
      deaths: table(fightIDs:$f, dataType:Deaths)}}}''', {'c': code, 'f': [fid]})
    rep = d['data']['reportData']['report']
    f = rep['fights'][0]
    dur = (f['endTime'] - f['startTime']) / 1000
    ents = rep['dt']['data']['entries']
    tot = sum(e['total'] for e in ents)
    dead = rep['deaths']['data']['entries']
    kb = {}
    for x in dead:
        a = (x.get('killingBlow') or {}).get('name', '?')
        kb[a] = kb.get(a, 0) + 1
    phases = [round((p['startTime'] - f['startTime']) / 1000, 1) for p in (f.get('phaseTransitions') or [])]
    print(f"\n{code}#{fid}: size {f['size']} {dur:.1f} s, phases at {phases}, raid damage taken {tot/1e6:.1f} M ({tot/dur/1e3:.0f} k/s), deaths {len(dead)} {kb}")
    dd = rep['dd']['data']['entries']
    ddt = sum(e['total'] for e in dd)
    print(f"  raid damage done {ddt/1e6:.1f} M ({ddt/dur/1e3:.0f} k/s) by target:")
    for e in sorted(dd, key=lambda e: -e['total'])[:10]:
        print(f"    {e.get('name')} {e.get('guid')}: {e['total']/1e6:.1f} M")
        done.setdefault((e.get('guid'), e.get('name')), []).append(e['total'])
    for e in ents:
        names[e['guid']] = e['name']
        taken.setdefault(e['guid'], []).append(e['total'] / dur)
    c = q('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:Casts,hostilityType:Enemies,limit:5000){data}}}}''',
          {'c': code, 's': f['startTime'], 'e': f['endTime']})
    casts = {}
    for ev in c['data']['reportData']['report']['events']['data']:
        if ev.get('type') != 'cast': continue
        casts.setdefault(ev['abilityGameID'], []).append(round((ev['timestamp'] - f['startTime']) / 1000, 1))
    for aid, ts in sorted(casts.items()):
        print(f"    cast {aid} {names.get(aid, '')}: n {len(ts)} {ts[:14]}")
print(f"\nmedian raid damage done by target over {len(pick)} kills")
for (g, nm), v in sorted(done.items(), key=lambda kv: -statistics.median(kv[1] + [0] * (len(pick) - len(kv[1])))):
    v2 = v + [0] * (len(pick) - len(v))
    print(f"  {g} {nm:<32} {statistics.median(v2)/1e6:8.1f} M  in {len(v)}/{len(pick)}")
print(f"\nmedian damage taken per second by ability over {len(pick)} kills (0 where absent)")
rows = []
for aid, v in taken.items():
    v = v + [0.0] * (len(pick) - len(v))
    rows.append((statistics.median(v), aid, names[aid], len(pick) - v.count(0.0)))
for m, aid, nm, n in sorted(rows, reverse=True):
    print(f"  {aid:>8} {nm:<32} {m/1e3:8.1f} k/s  in {n}/{len(pick)}")
