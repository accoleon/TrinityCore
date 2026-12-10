#!/usr/bin/env python3
"""The Twin Fangs (encounter 3421) on retail raid finder (Warcraft Logs difficulty 1), from Warcraft Logs v2: the kills nearest the
median duration, the raid's damage taken by ability (per kill, then the median per ability), deaths with their killing
ability, and the enemies' cast timeline of each kill. Credentials from ~/.config/wcl.env (never printed).
Usage: twinfangs.py RAWDIR [N]"""
import base64, hashlib, json, os, statistics, sys, urllib.request
RAW = sys.argv[1]
N = int(sys.argv[2]) if len(sys.argv) > 2 else 12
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
    d = q('''query($p:Int){worldData{encounter(id:3421){characterRankings(difficulty:1, metric:dps, page:$p)}}}''', {'p': page})
    cr = d['data']['worldData']['encounter']['characterRankings']
    codes.update(x['report']['code'] for x in cr.get('rankings', []))
    if not cr.get('hasMorePages'): break
kills = []
seen = set()
for code in sorted(codes):
    rep = q('''query($c:String!){reportData{report(code:$c){startTime fights{id encounterID difficulty kill startTime endTime}}}}''', {'c': code})['data']['reportData']['report']
    for f in rep['fights']:
        if f['encounterID'] == 3421 and f['kill'] and f['difficulty'] == 1:
            k = round((rep['startTime'] + f['startTime']) / 10000)
            if k not in seen:
                seen.add(k)
                kills.append((f['endTime'] - f['startTime'], code, f['id']))
kills.sort()
print(f"raid finder kills read: {len(kills)} from {len(codes)} reports; median {kills[len(kills)//2][0]/1000:.1f} s, range {kills[0][0]/1000:.0f}-{kills[-1][0]/1000:.0f} s")
mid = len(kills) // 2
pick = [{'report': {'code': c, 'fightID': i}} for _, c, i in kills[max(0, mid - N // 2): mid + (N - N // 2)]]
per_ability = {}
names = {}
for r in pick:
    code, fid = r['report']['code'], r['report']['fightID']
    d = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){fights(fightIDs:$f){id size kill startTime endTime}
      dt: table(fightIDs:$f, dataType:DamageTaken, hostilityType:Friendlies, viewBy:Ability)
      deaths: table(fightIDs:$f, dataType:Deaths)}}}''', {'c': code, 'f': [fid]})
    rep = d['data']['reportData']['report']
    f = rep['fights'][0]
    dur = (f['endTime'] - f['startTime']) / 1000
    ents = rep['dt']['data']['entries']
    tot = sum(e['total'] for e in ents)
    dead = rep['deaths']['data']['entries']
    kills = {}
    for x in dead:
        a = (x.get('killingBlow') or {}).get('name', '?')
        kills[a] = kills.get(a, 0) + 1
    print(f"{code}#{fid}: size {f['size']} {dur:.1f} s, raid damage taken {tot/1e6:.1f} M ({tot/dur/1e3:.0f} k/s), deaths {len(dead)} {kills}")
    for e in ents:
        names[e['guid']] = e['name']
        per_ability.setdefault(e['guid'], []).append(e['total'] / dur)
    # the enemies' casts (begincast and cast), first 400 s
    c = q('''query($c:String!,$s:Float,$e:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:Casts,hostilityType:Enemies,limit:3000){data}}}}''',
          {'c': code, 's': f['startTime'], 'e': f['endTime']})
    seen = {}
    for ev in c['data']['reportData']['report']['events']['data']:
        if ev.get('type') != 'cast': continue
        seen.setdefault(ev['abilityGameID'], []).append(round((ev['timestamp'] - f['startTime']) / 1000, 1))
    for aid, ts in sorted(seen.items()):
        print(f"    cast {aid} {names.get(aid, '')}: {ts[:12]}")
print(f"\nmedian damage taken per second by ability over {len(pick)} kills (0 where absent)")
rows = []
for aid, v in per_ability.items():
    v = v + [0.0] * (len(pick) - len(v))
    rows.append((statistics.median(v), aid, names[aid], len(pick) - v.count(0.0)))
for m, aid, nm, n in sorted(rows, reverse=True):
    print(f"  {aid:>8} {nm:<32} {m/1e3:8.1f} k/s  in {n}/{len(pick)}")

# Toxic Fumes (1294976): its source and when it hits, in the first kill picked.
code, fid = pick[0]['report']['code'], pick[0]['report']['fightID']
rep = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){fights(fightIDs:$f){startTime endTime} masterData{actors{id gameID name type}}}}}''', {'c': code, 'f': [fid]})['data']['reportData']['report']
f = rep['fights'][0]
actors = {a['id']: a for a in rep['masterData']['actors']}
for aid in (1294976, 1297338, 1292552):
    ev = q('''query($c:String!,$s:Float,$e:Float,$a:Float){reportData{report(code:$c){events(startTime:$s,endTime:$e,dataType:DamageTaken,hostilityType:Friendlies,abilityID:$a,limit:10000){data}}}}''',
           {'c': code, 's': f['startTime'], 'e': f['endTime'], 'a': aid})['data']['reportData']['report']['events']['data']
    ev = [x for x in ev if x.get('type') == 'damage']
    if not ev:
        print(f"{code}#{fid} {aid}: no damage events"); continue
    src = {}
    for x in ev:
        a = actors.get(x.get('sourceID'), {})
        src[(a.get('gameID'), a.get('name'))] = src.get((a.get('gameID'), a.get('name')), 0) + 1
    ts = sorted({round((x['timestamp'] - f['startTime']) / 1000, 1) for x in ev})
    per = sum(x.get('amount', 0) + x.get('absorbed', 0) for x in ev) / len(ev)
    print(f"{code}#{fid} {aid}: {len(ev)} hits, mean {per:.0f} per hit, sources {src}, distinct times {len(ts)} first {ts[:8]} last {ts[-4:]}")
