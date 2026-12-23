"""Per pooled run: the players' classes and specializations, and the enemies' heals and buffs (Warcraft Logs, --live fetches what the cache lacks).
Usage: extract_more.py RETAIL.json OUT.json [--live]   -> {code: {players: {id: [name, class]}, heals: [...], buffs: [...]}}; heals and buffs only for keys of +18 and more"""
import json, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'i1903al')); import recon
w = recon.wcllib.GuardedWcl(recon.CACHE, offline='--live' not in sys.argv, reserve=300, wait=False, log=lambda m: print(m, file=sys.stderr))
more = {c.split('#')[0]: int(c.split('#')[1]) for c in (l.split()[1] for l in open(Path(__file__).with_name('more-runs.txt')))}
fight = {c: f for _, c, f in recon.runs()} | more
out = {}
for r in json.load(open(sys.argv[1]))['runs']:
    c = r['code']; f = fight[c]
    a = w.query('{ reportData { report(code: "%s") { masterData { actors(type: "Player") { id name subType } } } } }' % c)['reportData']['report']['masterData']['actors']
    o = out[c] = dict(level=r['level'], tank=r['tank'], players={p['id']: [p['name'], p['subType']] for p in a})
    n = recon.meta(w, c, f); o['npc'] = {x['id']: x['gameID'] for x in n['masterData']['actors'] if not x.get('petOwner')}; o['t0'] = n['fights'][0]['startTime']
    if r['level'] >= 18 and r['hits']:
        o['heals'] = recon.events(w, c, f, 'Healing', 'Enemies'); o['buffs'] = recon.events(w, c, f, 'Buffs', 'Enemies')
    print(r['level'], c, o['players'].get(r['tank']), len(o.get('heals', [])), len(o.get('buffs', [])))
json.dump(out, open(sys.argv[2], 'w')); print(w.snap)
