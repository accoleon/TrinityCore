import sqlite3, json, sys
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
tanks = [r for r in c.execute("select guid,name from bot where class=10")]
print("tank  stag  clrPB  clr0  tick_hr  tick_abs  tick_orig  tickN  window_s")
for g, name in tanks:
    r = c.execute("select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (run, g)).fetchone()[0]
    if not r: continue
    t0 = r - 3000
    td = c.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>?", (run, g, r)).fetchone()[0] or r + 55000
    td = min(td, r + 55000)
    S = dict(stag=0, clr=0, clr0=0, hr=0, ab=0, orig=0, n=0)
    for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ?", (run, g, t0, td)):
        d = json.loads(p)
        if d.get('spell') == 124255 and not d.get('source_entry'):
            S['hr'] += d.get('health_removed', 0); S['ab'] += d.get('absorbed', 0); S['orig'] += d.get('original', 0) or d.get('damage', 0); S['n'] += 1
        else:
            S['stag'] += d.get('staggered', 0)
    for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='stagger_cleared' and t between ? and ?", (run, g, t0, td)):
        d = json.loads(p)
        if d.get('spell'): S['clr'] += d['amount']
        else: S['clr0'] += d['amount']
    M = lambda v: f"{v/1e6:6.1f}M"
    print(name, M(S['stag']), M(S['clr']), M(S['clr0']), M(S['hr']), M(S['ab']), M(S['orig']), S['n'], f"{(td-t0)/1000:.0f}")
