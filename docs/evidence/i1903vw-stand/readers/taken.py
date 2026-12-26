"""taken.py DB...: abilities that struck our members off the tank against the logs' hits a key (LOGS.json of takenlogs.py in $LOGS): those the logs' players take at most a fifth as often, by deaths, then hits."""
import json, os, sqlite3, sys, collections as C
from common import spell
Lg = json.load(open(os.environ['LOGS'])); H, D, K = C.Counter(), C.Counter(), 0
for f in sys.argv[1:]:
    c = sqlite3.connect(f'file:{f}?mode=ro', uri=True)
    for k, run, a, b, el in c.execute('select id,run_id,started_ms,ended_ms,elapsed_ms from keystone_run').fetchall():
        b = b or a + 2100000; K += 1; g = ','.join(str(r[0]) for r in c.execute("select guid from keystone_member where keystone_run=? and role<>'tank'", (k,)))
        for s, n, d in c.execute(f"select spell,count(*),sum(coalesce(killed,0)) from damage_taken where run_id={run} and guid in ({g}) and t between {a} and {b} and spell>0 and health_removed+coalesce(absorbed,0)>0 group by 1"): H[s] += n; D[s] += d or 0
out = sorted(((D[s], H[s] / K, Lg['off'].get(str(s), 0) / Lg['logs'], s) for s in H if H[s] / K > 5 * Lg['off'].get(str(s), 0) / Lg['logs']), reverse=True)
print(K, 'keys;', Lg['logs'], 'logs; deaths, hits a key ours, the logs')
for d, o, l, s in out[:28]: print(f'  {d} {o:.2f} {l:.2f} {spell(s)}')
