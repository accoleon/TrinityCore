import sqlite3, json, sys
db, run, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
binw = float(sys.argv[4]) if len(sys.argv) > 4 else 3.0
c = sqlite3.connect(db)
g = c.execute("select guid from bot where name=?", (name,)).fetchone()[0]
t0 = c.execute("select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (run, g)).fetchone()[0]
td = c.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>?", (run, g, t0)).fetchone()[0] or t0 + 60000
members = [r[0] for r in c.execute("select distinct guid from event where run_id=? and feature='heal' and type='done' and t between ? and ? and json_extract(payload,'$.target')=?", (run, t0, td, name))]
B = {}
def b(t): return int((t - t0) / 1000 // binw)
for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ?", (run, g, t0 - 3000, td)):
    d = json.loads(p); k = B.setdefault(b(t), dict(orig=0, hr=0, tick=0, stag=0, abs=0, hp=0, heal=0, clr=0, pool=0, att=set(), casts=[]))
    if d.get('spell') == 124255 and not d.get('source_entry'):
        k['tick'] += d.get('health_removed', 0)
    else:
        k['orig'] += d.get('original', 0); k['hr'] += d.get('health_removed', 0); k['stag'] += d.get('staggered', 0)
        if d.get('source_guid'): k['att'].add(d['source_guid'])
    for part in (d.get('absorbs') or '').split(','):
        if ':' in part and not part.startswith('115069'):
            k['abs'] += int(part.split(':')[1])
    k['hp'] = d.get('hp', 0) * 100 // max(1, d.get('max_hp', 1))
for t, p in c.execute("select t,payload from event where run_id=? and feature='heal' and type='done' and t between ? and ? and json_extract(payload,'$.target')=?", (run, t0 - 3000, td, name)):
    d = json.loads(p); k = B.setdefault(b(t), dict(orig=0, hr=0, tick=0, stag=0, abs=0, hp=0, heal=0, clr=0, pool=0, att=set(), casts=[]))
    k['heal'] += d.get('effective', 0) or 0
for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='stagger_cleared' and t between ? and ?", (run, g, t0 - 3000, td)):
    d = json.loads(p); k = B.setdefault(b(t), dict(orig=0, hr=0, tick=0, stag=0, abs=0, hp=0, heal=0, clr=0, pool=0, att=set(), casts=[]))
    k['clr'] += d.get('amount', 0); k['pool'] = d.get('pool_before', 0)
NAMES = {119582: 'PB', 1241059: 'CI', 322507: 'CB', 132578: 'Niu', 115203: 'Fort', 115399: 'BoB', 322101: 'EH', 121253: 'KS', 115181: 'BoF', 205523: 'BoK', 100780: 'TP', 101546: 'SCK', 1262468: 'pot', 115176: 'ZM'}
for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature in ('rotation','cooldown') and type in ('cast_verified','cast') and t between ? and ?", (run, g, t0 - 3000, td)):
    d = json.loads(p)
    if 'spell' not in d or d.get('what'): continue
    k = B.setdefault(b(t), dict(orig=0, hr=0, tick=0, stag=0, abs=0, hp=0, heal=0, clr=0, pool=0, att=set(), casts=[]))
    k['casts'].append(NAMES.get(d['spell'], str(d['spell'])))
print(f"{name} stand t0={t0} death +{(td-t0)/1000:.1f}s; per {binw}s, k/s")
print("bin   hp%  incoming  hrem  tick  stag  clr  pool  absorb  heal  attackers casts")
for i in sorted(B):
    k = B[i]; f = lambda v: f"{v/binw/1000:6.0f}"
    print(f"{i*binw:+5.0f} {k['hp']:4d} {f(k['orig'])} {f(k['hr'])} {f(k['tick'])} {f(k['stag'])} {f(k['clr'])} {k['pool']/1000:6.0f} {f(k['abs'])} {f(k['heal'])} {len(k['att']):3d} {' '.join(k['casts'])}")
