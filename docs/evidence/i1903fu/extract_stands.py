"""The tank's places in the recorded fights at the formation 11000608 before the patrol joined, from i1903dd's telemetry (RAW-WINDOWS.md), run 5.

usage: python3 extract_stands.py <unpacked bots-events-final.sqlite> > stands.json"""
import collections, json, sqlite3, sys
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
names={g:n for g,n in db.execute('select guid,name from bot')}
ROLE={'Viadok':'T','Kukokarn':'H','Saedraglia':'F','Tretrarrei':'A','Tuflashor':'O'}
who=lambda n: next((v for k,v in ROLE.items() if n and n.startswith(k)),None)
eng=[(t,json.loads(p)) for t,p in db.execute("select t,payload from event where run_id=5 and feature='pull' and type='engaged' order by t")]
hold=[(t,json.loads(p)) for t,p in db.execute("select t,payload from event where run_id=5 and feature='pull' and type='hold_spot' order by t")]
FORM = {11000608, 11000611, 11000613, 11000618, 11000619}
out = {}
for s in ("xc", "xd", "ya", "yb", "yd", "yg"):      # the parties that pulled it alone, its head's point the hold spot
    G = next(d["group"] for t, d in eng if d["victim"].endswith(s) and who(d["victim"]))
    t0 = min(t for t, d in eng if d["group"] == G and d["spawn_id"] in FORM)
    join = next(t for t, d in eng if d["group"] == G and d["spawn_id"] == 11000565 and t > t0 - 1000)
    g = next(g for g, n in names.items() if n.endswith(s) and who(n) == "T"); tr = {}
    for t, x, y in db.execute("select t,x,y from event where run_id=5 and guid=? and x is not null and map=2825 and t between ? and ? order by t", (g, t0, join)): tr[(t - t0) // 1000] = (round(x, 1), round(y, 1))
    out[s] = {"join_s": round((join - t0) / 1000, 1), "tank": tr}
print(json.dumps(out))
