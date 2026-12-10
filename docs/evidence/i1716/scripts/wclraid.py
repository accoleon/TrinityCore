#!/usr/bin/env python3
"""Warcraft Logs v2, the telemetry encounter reference's method with more kills and casts: K raid finder (difficulty 1) kill
fights of ENCOUNTER from the report codes of characterRankings pages 1..PAGES (shuffled, seed 1716), and per spec over every
player of the spec in those fights: the median dps (pets included, the table's total), active time, per ability the median
share of the player's damage and the median casts per minute. Credentials from ~/.config/wcl.env (never printed).
Usage: wclraid.py RAWDIR ENCOUNTER K PAGES SPEC-ICON... (icon as Warcraft Logs names it, e.g. Hunter-Survival)"""
import base64, hashlib, json, os, random, statistics, sys, urllib.request
RAW, ENC, K, PAGES, SPECS = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), sys.argv[5:]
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
    else: json.dump(d, open(p, 'w'))
    return d
codes = set()
for page in range(1, PAGES + 1):
    cr = q('''query($e:Int!,$p:Int){worldData{encounter(id:$e){characterRankings(difficulty:1, metric:dps, page:$p)}}}''', {'e': ENC, 'p': page})['data']['worldData']['encounter']['characterRankings']
    codes.update(x['report']['code'] for x in cr.get('rankings', []))
    if not cr.get('hasMorePages'): break
keys = sorted(codes); random.Random(1716).shuffle(keys)
fights, seen = [], set()
for code in keys:
    if len(fights) >= K: break
    rep = q('''query($c:String!){reportData{report(code:$c){startTime fights{id encounterID difficulty kill startTime endTime}}}}''', {'c': code})['data']['reportData']['report']
    for f in rep['fights']:
        if f['encounterID'] == ENC and f['kill'] and f['difficulty'] == 1:
            k = round((rep['startTime'] + f['startTime']) / 10000)
            if k not in seen:
                seen.add(k); fights.append((code, f['id'], (f['endTime'] - f['startTime']) / 1000))
fights = fights[:K]
acc = {s: [] for s in SPECS}
names = {}
for code, fid, dur in fights:
    d = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){dd: table(fightIDs:$f, dataType:DamageDone) cs: table(fightIDs:$f, dataType:Casts)}}}''',
          {'c': code, 'f': [fid]})['data']['reportData']['report']
    dd, cs = d['dd']['data'], d['cs']['data']
    secs = dd.get('totalTime', 0) / 1000
    casts = {e['id']: e for e in cs['entries'] if e.get('type') not in ('Pet', 'NPC')}
    for e in dd['entries']:
        if e.get('type') in ('Pet', 'NPC') or e.get('icon') not in acc or not e['total']: continue
        ab = {}
        for a in e.get('abilities', []):
            ab[a['guid']] = a['total'] / e['total']; names[a['guid']] = a['name']
        cpm = {}
        for a in casts.get(e['id'], {}).get('abilities', []):
            cpm[a['guid']] = a['total'] / secs * 60; names.setdefault(a['guid'], a['name'])
        pet = sum(p['total'] for p in e.get('pets', [])) / e['total']
        acc[e['icon']].append(dict(rate=e['total'] / secs, active=e.get('activeTime', 0) / 1000 / secs, ab=ab, cpm=cpm, pet=pet,
                                   ilvl=e.get('itemLevel', 0), dur=secs))
print(f"encounter {ENC} raid finder: {len(fights)} kill fights (report codes of rankings pages 1-{PAGES}, seed 1716), "
      f"durations {statistics.median([f[2] for f in fights]):.0f} s median")
for s in SPECS:
    L = acc[s]
    if not L: print(f"\n{s}: none"); continue
    med = statistics.median
    print(f"\n{s}: n {len(L)}, median dps {med([x['rate'] for x in L]):.0f} (quartiles {statistics.quantiles([x['rate'] for x in L], n=4)[0]:.0f}-"
          f"{statistics.quantiles([x['rate'] for x in L], n=4)[2]:.0f}), active {100 * med([x['active'] for x in L]):.0f}%, pets {100 * med([x['pet'] for x in L]):.1f}%, "
          f"item level {med([x['ilvl'] for x in L]):.1f}")
    ids = {g for x in L for g in x['ab']} | {g for x in L for g in x['cpm']}
    rows = [(g, med([x['ab'].get(g, 0) for x in L]), med([x['cpm'].get(g, 0) for x in L])) for g in ids]
    for g, sh, c in sorted(rows, key=lambda r: (-r[1], -r[2])):
        if sh < 0.003 and c < 0.2: continue
        print(f"  {g:>8} {names.get(g, '')[:30]:<30} share {100 * sh:5.1f}%  casts/min {c:5.2f}")
