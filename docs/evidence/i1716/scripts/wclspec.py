#!/usr/bin/env python3
"""Warcraft Logs v2: one spec on one encounter's raid finder (difficulty 1). The N ranked players nearest the median dps
(rankings pages 1-3), each player's damage done by ability (pets included) and casts by ability over the fight. Prints the
median dps, active time and per ability the median damage share, damage per second and casts per minute.
Credentials from ~/.config/wcl.env (never printed). Usage: wclspec.py RAWDIR ENCOUNTER CLASS SPEC [N]"""
import base64, hashlib, json, os, statistics, sys, urllib.request
RAW, ENC, CLS, SPEC = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
N = int(sys.argv[5]) if len(sys.argv) > 5 else 10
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
ranks = []
for page in (1, 2, 3):
    d = q('''query($e:Int!,$c:String!,$s:String!,$p:Int){worldData{encounter(id:$e){characterRankings(difficulty:1, metric:dps, className:$c, specName:$s, page:$p)}}}''',
          {'e': ENC, 'c': CLS, 's': SPEC, 'p': page})
    cr = d['data']['worldData']['encounter']['characterRankings']
    ranks += cr.get('rankings', [])
    if not cr.get('hasMorePages'): break
ranks.sort(key=lambda r: r['amount'])
mid = len(ranks) // 2
pick = ranks[max(0, mid - N // 2): mid + (N - N // 2)]
print(f"{CLS} {SPEC} encounter {ENC} raid finder: {len(ranks)} ranked players read, median dps {ranks[mid]['amount']:.0f}; the {len(pick)} nearest the median "
      f"({pick[0]['amount']:.0f}-{pick[-1]['amount']:.0f})")
share, dps, cpm, names, pets = {}, {}, {}, {}, []
for r in pick:
    code, fid = r['report']['code'], r['report']['fightID']
    rep = q('''query($c:String!,$f:[Int]!){reportData{report(code:$c){masterData{actors(type:"Player"){id name}} fights(fightIDs:$f){startTime endTime}}}}''',
            {'c': code, 'f': [fid]})['data']['reportData']['report']
    sid = next((a['id'] for a in rep['masterData']['actors'] if a['name'] == r['name']), None)
    if sid is None: continue
    f = rep['fights'][0]; dur = (f['endTime'] - f['startTime']) / 1000
    d = q('''query($c:String!,$f:[Int]!,$s:Int){reportData{report(code:$c){
        dd: table(fightIDs:$f, dataType:DamageDone, sourceID:$s, viewBy:Ability)
        cs: table(fightIDs:$f, dataType:Casts, sourceID:$s, viewBy:Ability)
        src: table(fightIDs:$f, dataType:DamageDone, sourceID:$s)}}}''', {'c': code, 'f': [fid], 's': sid})['data']['reportData']['report']
    ents = d['dd']['data']['entries']; tot = sum(e['total'] for e in ents)
    for e in ents:
        names[e['guid']] = e['name']
        share.setdefault(e['guid'], {})[r['name']] = 100 * e['total'] / tot
        dps.setdefault(e['guid'], {})[r['name']] = e['total'] / dur
    for e in d['cs']['data']['entries']:
        names.setdefault(e['guid'], e['name'])
        cpm.setdefault(e['guid'], {})[r['name']] = e['total'] / dur * 60
    se = d['src']['data']['entries']
    pet = sum(p.get('total', 0) for e in se for p in e.get('pets', []))
    act = next((e.get('activeTime', 0) for e in se), 0)
    pets.append(pet / tot * 100 if tot else 0)
    print(f"  {r['name']:<14} {code}#{fid} {dur:6.1f} s  ranked dps {r['amount']:8.0f}  table dps {tot/dur:8.0f}  pet share {pets[-1]:5.1f}%  active {100*act/dur/1000:5.1f}%  ilvl {r.get('bracketData', '')}")
n = len(pick)
med = lambda m, g: statistics.median([m.get(g, {}).get(r['name'], 0) for r in pick])
print(f"\nper ability, median over the {n} players (0 where absent): share%, dps, casts/min; pet share median {statistics.median(pets):.1f}%")
for g in sorted(set(share) | set(cpm), key=lambda g: -med(share, g)):
    if med(share, g) < 0.3 and med(cpm, g) < 0.3: continue
    print(f"  {g:>8} {names.get(g, ''):<32} {med(share, g):6.1f} {med(dps, g):9.0f} {med(cpm, g):6.2f}")
