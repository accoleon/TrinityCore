"""Our Brewmasters' attack power, critical strike percent and Agility (auto attack rows: ap, crit_pct, primary), median per
5 s bin from the first stand (pull chain 'stand'), and Devastating Power 1310414 stacks from the tracked-aura rows; with crit_rating rows, the Devastating Power rating the auras field carries.
usage: apcrit.py DB RUN [--skip SFX,...]"""
import sqlite3, json, sys, statistics, collections
db, run = sys.argv[1], int(sys.argv[2])
skip = set(sys.argv[4].split(',')) if len(sys.argv) > 4 and sys.argv[3] == '--skip' else set()
c = sqlite3.connect(db)
bins = collections.defaultdict(lambda: collections.defaultdict(list))
dpmin = []
for g, name in c.execute("select guid,name from bot where class=10"):
    if name[-2:] in skip:
        continue
    r = c.execute("select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (run, g)).fetchone()[0]
    if not r: continue
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='white' and t between ? and ?", (run, g, r - 10000, r + 40000)):
        d = json.loads(p); b = int((t - r) // 5000) * 5
        for k in ('ap', 'crit_pct', 'crit_rating', 'primary', 'vers_pct'):
            if d.get(k) is not None: bins[k][b].append(d[k])
        if 'crit_rating' in d:
            dp = sum(float(a) for s_, a in (x.split(':') for x in (d.get('auras') or '').split(',') if ':' in x) if s_ == '1310414')
            bins['dp_rating'][b].append(dp)
            if dp: dpmin.append(dp)
    stacks, last = 0, {}
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='metrics' and type='aura' and json_extract(payload,'$.spell')=1310414 and t between ? and ? order by t", (run, g, r - 10000, r + 40000)):
        d = json.loads(p); bins['dp_stacks'][int((t - r) // 5000) * 5].append(d.get('stacks') if d['what'] == 'apply' else max(0, (d.get('stacks') or 1) - 1))
if dpmin:
    print('Devastating Power rating: smallest amount seen (one stack)', min(dpmin))
for k, v in bins.items():
    print(f"{k:9s} " + ' '.join(f"{b:+d}s:{statistics.median(x):.1f}(n{len(x)})" for b, x in sorted(v.items())))
