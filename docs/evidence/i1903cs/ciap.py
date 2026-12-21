"""Our Celestial Infusion 1241059 shields that ran out (remove_mode 4: absorbed in full) per attack power at the apply
(the nearest auto attack row's ap within 3 s): the shield size over attack power, against the reference's 117-124.
usage: ciap.py DB RUN"""
import sqlite3, json, sys, statistics, bisect
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
out = []
for g, name in c.execute("select guid,name from bot where class=10"):
    w = [(t, json.loads(p)['ap']) for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='white' order by t", (run, g))]
    ts = [t for t, _ in w]
    ev = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='metrics' and type='aura' and json_extract(payload,'$.spell')=1241059 order by t", (run, g))]
    for i, (t, d) in enumerate(ev):
        if d['what'] != 'apply' or i + 1 >= len(ev) or ev[i + 1][1]['what'] != 'remove' or ev[i + 1][1].get('remove_mode') != 4:
            continue
        end = ev[i + 1][0]
        s = 0
        for (p,) in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? and payload like '%1241059:%'", (run, g, t, end)):
            for part in json.loads(p)['absorbs'].split(','):
                if part.startswith('1241059:'): s += int(part.split(':')[1])
        j = bisect.bisect_left(ts, t)
        best = min((k for k in (j - 1, j) if 0 <= k < len(ts)), key=lambda k: abs(ts[k] - t), default=None)
        if best is None or abs(ts[best] - t) > 3000: continue
        out.append((s / w[best][1], s, w[best][1]))
r = sorted(x[0] for x in out)
print(f"exhausted shields {len(r)}: absorbed / attack power median {statistics.median(r):.1f} quartiles {[round(x,1) for x in statistics.quantiles(r, n=4)]}; absorbed median {statistics.median(x[1] for x in out):.0f}, ap median {statistics.median(x[2] for x in out):.0f}")
